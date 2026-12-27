// The list of the players of a network game: a console for each seat with a sign of what its player
// does. The host has keys there for a player who does not end the quarter (P17 3.8).
#include "Players.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "../imgui/Widgets.hpp"
#include "../skin/Shell.hpp"
#include "../skin/Skin.hpp"
#include "../skin/Stage.hpp"
#include "Parts.hpp"
#include "imgui.h"

namespace eos::frontend {

namespace {

using skin::Box;
using skin::px;

const char *stateText(const NetSeat &seat) {
  switch (seat.progress) {
  case NetProgress::Ended:
    return "has ended";
  case NetProgress::EndedByHost:
    return "ended by the host";
  case NetProgress::ComputerStands:
    return "a computer stands in";
  case NetProgress::Playing:
    break;
  }
  return seat.presence == NetPresence::Here ? "playing" : "away";
}

struct SeatSign {
  skin::Icon icon;
  ImU32 light;
};

SeatSign seatSign(const NetSeat &seat) {
  using skin::Icon;
  switch (seat.progress) {
  case NetProgress::Ended:
    return {Icon::kCheck, skin::kEarnLight};
  case NetProgress::EndedByHost:
    return {Icon::kNext, skin::kEarnLight};
  case NetProgress::ComputerStands:
    return {Icon::kChip, skin::kEnhanceLight};
  case NetProgress::Playing:
    break;
  }
  return seat.presence == NetPresence::Here ? SeatSign{Icon::kWait, skin::kBreakLight}
                                            : SeatSign{Icon::kDish, IM_COL32(255, 104, 84, 255)};
}

// A console of a seat. `keys` pixels at its foot are for the host's keys.
void seatConsole(UiState &ui, std::size_t s, ImU32 colour, const Box &box, float keys) {
  using namespace skin;
  const NetView &net = ui.net;
  const NetSeat &seat = net.seats[s];
  const auto &c = colours();
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const bool person = seat.kind == game::PlayerKind::kHuman, own = person && s == net.seat;
  const std::string name = seat.name.empty() ? "Slot " + std::to_string(s + 1) : seat.name;
  piece(draw, own ? Piece::kCardOn : Piece::kCard, box.lo, box.hi);
  draw->AddRectFilled(
      ImVec2(box.lo.x + px(5), box.lo.y + px(4)),
      ImVec2(box.hi.x - px(5), box.lo.y + px(8)),
      colour);
  text(
      draw,
      Face::kFigures,
      24,
      ImVec2(box.lo.x + px(18), box.lo.y + px(28)),
      c.glassDim,
      std::to_string(s + 1));
  if (own)
    text(
        draw,
        Face::kBold,
        17,
        ImVec2(box.hi.x - px(16), box.lo.y + px(28)),
        c.accent,
        "YOU",
        1,
        1.0f);
  const float mid = box.mid().x, room = box.w() - px(24);
  const SeatSign sign = person ? seatSign(seat) : SeatSign{Icon::kChip, c.glassDim};
  const bool waits = person && seat.progress == NetProgress::Playing;
  const float ring = 112, y = box.lo.y + px(24 + ring * 0.5f + 6);
  if (waits && !still()) { // a wave runs out from who still plays
    const float t =
        static_cast<float>(std::fmod(ImGui::GetTime() * 0.6 + static_cast<double>(s) * 0.25, 1.0));
    draw->AddCircle(
        ImVec2(mid, y),
        px(ring * 0.5f) * (1.0f + 0.30f * t),
        fade(sign.light, 0.5f * (1.0f - t)),
        64,
        std::max(1.0f, px(2)));
  }
  emblem(draw, sign.icon, ImVec2(mid, y), ring, sign.light);
  lamp(
      draw,
      ImVec2(
          mid - std::min(room, width(Face::kHead, 24, name) + px(30)) * 0.5f + px(7),
          y + px(ring * 0.5f + 34)),
      15,
      colour);
  fitText(
      draw,
      Face::kHead,
      24,
      ImVec2(mid + px(15), y + px(ring * 0.5f + 34)),
      c.glass,
      name,
      room - px(34),
      0.5f);
  const std::string state = person ? stateText(seat) : "a computer";
  fitText(
      draw,
      Face::kBody,
      20,
      ImVec2(mid, y + px(ring * 0.5f + 64)),
      person ? sign.light : c.glassDim,
      state,
      room,
      0.5f);
  if (!person)
    return;
  imgui::record(name + ": " + state, box.lo, box.hi, false);
  const float left = box.lo.x + px(12), right = box.hi.x - px(12), high = px(40), gap = px(7);
  if (own) {
    if (net.ended || net.standIn) {
      const float top = box.hi.y - px(14 + 50);
      if (primary(
              "Take back", ImVec2(left, top), ImVec2(right, top + px(50)), true, Icon::kPrevious))
        ui.netRequests.push_back(TakeBack{});
    }
    return;
  }
  if (!net.host)
    return;
  const auto id = static_cast<std::uint8_t>(s);
  const std::string tag = "##" + std::to_string(s + 1);
  float at = box.hi.y - keys;
  const auto keyRow = [&](const char *label, bool enabled, Icon mark) {
    const bool pressed =
        button(label + tag, ImVec2(left, at), ImVec2(right, at + high), enabled, mark, 18);
    at += high + gap;
    return pressed;
  };
  if (keyRow("End with moves so far", seat.progress == NetProgress::Playing, Icon::kNext))
    ui.netRequests.push_back(EndFor{id});
  if (keyRow("Computer plays", seat.progress != NetProgress::ComputerStands, Icon::kChip))
    ui.netRequests.push_back(StandIn{id});
  if (keyRow("Wait for them", seat.progress != NetProgress::Playing, Icon::kWait))
    ui.netRequests.push_back(WaitFor{id});
  if (keyRow("Release seat", seat.presence != NetPresence::Open, Icon::kExit))
    ui.netRequests.push_back(Release{id});
}

// The code of the game with a key that copies it, and for the host where the game can be reached.
void codeStrip(const NetView &net, const Box &box) {
  using namespace skin;
  const auto &c = colours();
  ImDrawList *draw = ImGui::GetWindowDrawList();
  piece(draw, Piece::kInset, box.lo, box.hi);
  const float mid = box.mid().y, copy = box.hi.x - px(10 + 120);
  float x = box.lo.x + px(16);
  text(draw, Face::kBold, 17, ImVec2(x, mid), c.glassDim, "CODE", 0, 1.5f);
  x += width(Face::kBold, 17, "CODE", 1.5f) + px(14);
  // Not in the letters of the readouts: it is read out and typed somewhere else.
  text(draw, Face::kHead, 28, ImVec2(x, mid), c.glass, net.code, 0, 3.0f);
  const float wide = width(Face::kHead, 28, net.code, 3.0f);
  imgui::record(net.code, ImVec2(x, box.lo.y), ImVec2(x + wide, box.hi.y), false);
  x += wide + px(20);
  const std::string note =
      net.reach.empty() ? "To join this game, or to come back to it." : net.reach.front();
  fitText(draw, Face::kBody, 18, ImVec2(x, mid), c.glassDim, note, copy - px(12) - x);
  float &copied = *ImGui::GetStateStorage()->GetFloatRef(ImGui::GetID("##copied"), -10.0f);
  const bool fresh = static_cast<float>(ImGui::GetTime()) - copied < 2.0f;
  if (button(
          fresh ? "Copied##code" : "Copy##code",
          ImVec2(copy, box.lo.y + px(10)),
          ImVec2(box.hi.x - px(10), box.hi.y - px(10)),
          true,
          fresh ? Icon::kCheck : Icon::kNone,
          18)) {
    ImGui::SetClipboardText(net.code.c_str());
    copied = static_cast<float>(ImGui::GetTime());
  }
}

} // namespace

void drawPlayersModal(const game::Game &game, UiState &ui) {
  using namespace skin;
  const NetView &net = ui.net;
  std::vector<std::size_t> shown;
  std::size_t people = 0, ready = 0;
  for (std::size_t s = 0; s < net.seats.size(); ++s) {
    if (net.seats[s].kind == game::PlayerKind::kEmpty)
      continue;
    shown.push_back(s);
    if (net.seats[s].kind != game::PlayerKind::kHuman)
      continue;
    ++people;
    ready += net.seats[s].progress != NetProgress::Playing ? 1U : 0U;
  }
  const float card = 286, gap = 12,
              keys = net.host    ? 4 * 47 + 8
      : net.ended || net.standIn ? 72
                                 : 14;
  // The code, for somebody who comes later or comes back.
  const float code = net.code.empty() ? 0 : 60 + 14;
  const float count = static_cast<float>(std::max<std::size_t>(shown.size(), 2));
  Box body;
  if (!beginDialog(
          "##players",
          "Players",
          Icon::kCrew,
          count * card + (count - 1) * gap + 44,
          34 + 24 + 232 + keys + 16 + code + 54 + 22,
          ui.modal == Modal::Players,
          body))
    return;
  const auto &c = colours();
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const float foot = body.hi.y, top = foot - px(54);
  const auto &setups = game.playerSetups();
  float x = body.lo.x;
  const float wide = (body.w() - px(gap) * (count - 1)) / count;
  for (const auto s : shown) {
    seatConsole(
        ui,
        s,
        playerColour(s < setups.size() ? setups[s].color : game::PlayerColor::kAmber),
        {ImVec2(x, body.lo.y), ImVec2(x + wide, top - px(16 + code))},
        px(keys));
    x += wide + px(gap);
  }
  if (code > 0)
    codeStrip(net, {ImVec2(body.lo.x, top - px(code)), ImVec2(body.hi.x, top - px(14))});
  // How many are ready, and the time that is left.
  const std::string words = ready == people ? "Everybody is ready."
                                            : std::to_string(ready) + " of " +
          std::to_string(people) + (ready == 1 ? " is ready." : " are ready.");
  const bool timed = net.secondsLeft >= 0;
  text(
      draw,
      Face::kHead,
      22,
      ImVec2(body.lo.x + px(4), timed ? top + px(16) : (top + foot) * 0.5f),
      c.ink,
      words);
  if (timed) {
    const int seconds = net.secondsLeft % 60;
    icon(draw, Icon::kClock, ImVec2(body.lo.x + px(14), top + px(42)), 20, c.dim);
    text(
        draw,
        Face::kBody,
        19,
        ImVec2(body.lo.x + px(32), top + px(42)),
        net.secondsLeft < 60 ? c.warn : c.dim,
        std::to_string(net.secondsLeft / 60) + (seconds < 10 ? ":0" : ":") +
            std::to_string(seconds) + " left");
  }
  if (button(
          "Close", ImVec2(body.hi.x - px(170), top), ImVec2(body.hi.x, foot), true, Icon::kCross))
    ui.modal = Modal::None;
  endDialog();
}

} // namespace eos::frontend
