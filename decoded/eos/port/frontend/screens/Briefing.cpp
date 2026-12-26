#include "Briefing.hpp"

#include <algorithm>
#include <string>
#include <vector>

#include "../../game/queries/Texts.hpp"
#include "../skin/Shell.hpp"
#include "../skin/Skin.hpp"
#include "../skin/Stage.hpp"
#include "Missions.hpp"
#include "imgui.h"

namespace eos::frontend {

namespace {

using namespace skin;

// The director's name by hand, `wide` pixels.
void signature(ImDrawList *draw, ImVec2 at, float wide, ImU32 ink) {
  // Strokes of a pen, each a run of curves: x, y in parts of the width.
  constexpr float kStrokes[][8] = {
      {0.03f, 0.30f, 0.05f, 0.16f, 0.06f, 0.06f, 0.08f, -0.02f}, // R
      {0.02f, 0.05f, 0.10f, -0.08f, 0.24f, -0.02f, 0.15f, 0.10f},
      {0.15f, 0.10f, 0.12f, 0.13f, 0.08f, 0.14f, 0.07f, 0.14f},
      {0.09f, 0.14f, 0.15f, 0.20f, 0.18f, 0.32f, 0.26f, 0.24f},
      {0.26f, 0.24f, 0.30f, 0.18f, 0.27f, 0.15f, 0.25f, 0.20f},
      {0.25f, 0.20f, 0.25f, 0.27f, 0.31f, 0.27f, 0.34f, 0.20f},
      {0.45f, 0.32f, 0.47f, 0.18f, 0.49f, 0.06f, 0.51f, -0.06f}, // K
      {0.64f, -0.04f, 0.58f, 0.06f, 0.52f, 0.13f, 0.47f, 0.17f},
      {0.50f, 0.15f, 0.56f, 0.18f, 0.58f, 0.28f, 0.64f, 0.27f},
      {0.64f, 0.27f, 0.68f, 0.24f, 0.67f, 0.17f, 0.64f, 0.21f},
      {0.64f, 0.21f, 0.62f, 0.28f, 0.68f, 0.28f, 0.70f, 0.20f},
      {0.70f, 0.20f, 0.69f, 0.28f, 0.72f, 0.20f, 0.74f, 0.20f},
      {0.74f, 0.20f, 0.77f, 0.20f, 0.74f, 0.29f, 0.79f, 0.24f},
      {0.79f, 0.24f, 0.81f, 0.19f, 0.83f, 0.20f, 0.82f, 0.25f},
      {0.82f, 0.25f, 0.83f, 0.30f, 0.92f, 0.22f, 0.99f, 0.12f},
      {0.06f, 0.37f, 0.30f, 0.33f, 0.62f, 0.33f, 0.90f, 0.31f}};
  const auto point = [&](float x, float y) { return ImVec2(at.x + x * wide, at.y + y * wide); };
  for (const auto &s : kStrokes)
    draw->AddBezierCubic(
        point(s[0], s[1]),
        point(s[2], s[3]),
        point(s[4], s[5]),
        point(s[6], s[7]),
        ink,
        std::max(1.2f, px(2.2f)),
        18);
}

void letter(ImDrawList *draw, const Box &box) {
  const bool paper = look() == Look::kFlightDeck; // the other look has it on a screen
  const ImU32 ink = paper ? IM_COL32(38, 40, 46, 255) : colours().glass,
              faint = paper ? IM_COL32(104, 102, 98, 255) : colours().glassDim;
  if (paper) {
    draw->AddRectFilled(
        ImVec2(box.lo.x + px(5), box.lo.y + px(7)),
        ImVec2(box.hi.x + px(5), box.hi.y + px(7)),
        IM_COL32(0, 0, 0, 90),
        px(2));
    draw->AddRectFilledMultiColor(
        box.lo,
        box.hi,
        IM_COL32(240, 235, 222, 255),
        IM_COL32(233, 227, 212, 255),
        IM_COL32(222, 215, 198, 255),
        IM_COL32(232, 226, 211, 255));
  } else {
    piece(draw, Piece::kInset, box.lo, box.hi);
    draw->PushClipRect(box.lo, box.hi, true);
    screenLines(draw, box);
    draw->PopClipRect();
  }
  const float in = px(36), left = box.lo.x + in, room = box.w() - 2 * in;
  // The head: an Earth with an orbit, and who writes.
  const ImU32 head = paper ? IM_COL32(30, 74, 128, 255) : colours().accent;
  icon(draw, Icon::kOrbit, ImVec2(left + px(26), box.lo.y + px(56)), 50, head);
  text(
      draw,
      Face::kHead,
      20,
      ImVec2(left + px(68), box.lo.y + px(46)),
      head,
      "FEDERATION OF",
      0,
      2.0f);
  text(
      draw,
      Face::kHead,
      20,
      ImVec2(left + px(68), box.lo.y + px(70)),
      head,
      "EARTH ORBIT STATIONS",
      0,
      2.0f);
  draw->AddRectFilled(
      ImVec2(left, box.lo.y + px(98)),
      ImVec2(left + room, box.lo.y + px(98) + std::max(1.0f, px(2))),
      fade(head, 0.75f));

  // The game has the text in lines; its last two are the name and the office.
  const auto lines = game::queries::briefingLetter();
  std::vector<std::string> parts(1);
  const std::size_t body = lines.size() > 2 ? lines.size() - 2 : lines.size();
  for (std::size_t i = 0; i < body; ++i) {
    const std::string line(lines[i]);
    const auto end = line.find_last_not_of(' ');
    parts.back() += (parts.back().empty() ? "" : " ") + line.substr(0, end + 1);
    if (end != std::string::npos && line[end] == '.')
      parts.emplace_back();
  }
  const float foot = px(148), space = box.hi.y - foot - box.lo.y - px(118);
  // The largest letters that leave room for all of it.
  float size = 24, step = 0;
  for (; size >= 17; size -= 1) {
    step = px(size * 1.42f);
    float high = 0;
    for (const auto &part : parts)
      high += part.empty()
          ? 0
          : static_cast<float>(wrapped(nullptr, Face::kBody, size, ImVec2(), 0, part, room, 0)) *
                  step +
              step * 0.45f;
    if (high <= space)
      break;
  }
  float y = box.lo.y + px(118) + step * 0.5f;
  for (const auto &part : parts) {
    if (!part.empty())
      y += static_cast<float>(
               wrapped(draw, Face::kBody, size, ImVec2(left, y), ink, part, room, step)) *
              step +
          step * 0.45f;
  }
  if (lines.size() > 2) {
    const float base = box.hi.y - px(26);
    signature(
        draw,
        ImVec2(left, base - px(100)),
        px(190),
        paper ? IM_COL32(34, 58, 132, 255) : colours().readout);
    text(draw, Face::kBold, 20, ImVec2(left, base - px(20)), ink, std::string(lines[body]));
    text(draw, Face::kBody, 18, ImVec2(left, base + px(3)), faint, std::string(lines[body + 1]));
  }
}

} // namespace

void drawBriefingModal(const game::Game &game, UiState &ui) {
  Box body;
  if (!beginDialog(
          "##briefing",
          "Message from EOS Central",
          Icon::kMail,
          1480,
          806,
          ui.modal == Modal::Briefing,
          body))
    return;
  const auto &c = colours();
  const auto &play = game.state().play;
  const std::size_t mission = game.mission();
  const auto facts =
      game::queries::missionFacts(mission, play.difficulty, play.rebalanced, play.shuttles);
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const float gap = px(18), side = px(470), keys = px(58);
  letter(draw, {body.lo, ImVec2(body.lo.x + side, body.hi.y)});

  // The mission: its place and what is to be built there, then the words.
  const Box right{ImVec2(body.lo.x + side + gap, body.lo.y), body.hi};
  const float in = px(20), room = right.w() - 2 * in, step = px(29);
  const auto lines =
      game::queries::missionBriefing(mission, play.rebalanced, play.difficulty, play.shuttles);
  float words = 0;
  for (const auto &line : lines)
    words +=
        static_cast<float>(wrapped(nullptr, Face::kBody, 22, ImVec2(), 0, line, room, 0)) * step +
        px(7);
  const float low = px(20) + words + px(10 + 62 + 16) + keys;
  const Box view{right.lo, ImVec2(right.hi.x, right.hi.y - low)};
  missionShow(draw, mission, view, "Your mission", facts.name);

  float y = view.hi.y + px(20) + step * 0.4f;
  for (const auto &line : lines) {
    y += static_cast<float>(
             wrapped(draw, Face::kBody, 22, ImVec2(right.lo.x + in, y), c.ink, line, room, step)) *
            step +
        px(7);
  }
  missionFigures(
      draw,
      facts,
      {ImVec2(right.lo.x, right.hi.y - keys - px(16 + 62)),
       ImVec2(right.hi.x, right.hi.y - keys - px(16))});
  if (primary(
          "Begin", ImVec2(right.hi.x - px(290), right.hi.y - keys), right.hi, true, Icon::kNext))
    closeBriefing(ui, game);
  endDialog();
}

} // namespace eos::frontend
