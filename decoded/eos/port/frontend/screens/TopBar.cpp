// The bar at the head of the game with the pages, the date and the money, and the foot (P11
// T9, 3.6).
#include "TopBar.hpp"

#include <algorithm>
#include <cmath>
#include <string>

#include "../../game/queries/Stations.hpp"
#include "../../game/queries/TopBar.hpp"
#include "../Format.hpp"
#include "../skin/Shell.hpp"
#include "Parts.hpp"
#include "Players.hpp"
#include "Questions.hpp"
#include "imgui.h"

namespace eos::frontend {

namespace {

namespace q = eos::game::queries;
using namespace skin;

// F1-F7 select tabs, Esc closes the top modal (3.5 keys).
void handleKeys(const game::Game &game, UiState &ui) {
  if (ImGui::GetIO().WantTextInput)
    return;
  if (ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
    closeTopModal(ui, game);
    return;
  }
  if (ui.modal != Modal::None)
    return;
  for (std::size_t function = 0; function < 7; ++function) {
    if (ImGui::IsKeyPressed(static_cast<ImGuiKey>(ImGuiKey_F1 + function), false))
      selectTab(ui, function, game);
  }
}

void showPlayer(const game::Game &game, UiState &ui, std::size_t player) {
  ui.player = player;
  const auto owned = q::stations(game, player);
  ui.station = owned.empty() ? 0 : owned.front().index;
  ui.cell = UiState::kNoCell;
  ui.module.reset();
  ui.tradeModule.reset();
  ui.loadModule.reset();
  resetMoneyEntries(ui);
}

// One's own quarter can be ended, in a network game only by whom it is played.
bool mayEndQuarter(const UiState &ui, const q::TopBar &bar) {
  return bar.phase == game::Phase::kPlayerTurn &&
      (ui.net.phase == NetPhase::Off ||
       (ui.net.phase == NetPhase::Playing && !ui.net.ended && !ui.net.standIn));
}

// Returns where the last tab ends.
float drawTabs(const q::TopBar &bar, UiState &ui, float left, float wide) {
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const auto &c = colours();
  float x = left;
  for (const auto &entry : kTabs) {
    if (entry.tab == Tab::Shuttles && !bar.rules.shuttles)
      continue;
    const bool active = ui.tab == entry.tab;
    const ImVec2 lo(x, px(8)), hi(x + wide, px(kTopHeight - 9));
    const auto state = hit(entry.name, lo, hi);
    if (state.pressed)
      ui.tab = entry.tab;
    const float mid = (lo.x + hi.x) * 0.5f;
    piece(draw, active ? Piece::kTabOn : state.hovered ? Piece::kTabHot : Piece::kTab, lo, hi);
    const ImU32 ink = active ? c.tabOn : c.tab;
    icon(draw, entry.icon, ImVec2(mid, lo.y + px(21)), 25, ink);
    text(draw, Face::kHead, 23, ImVec2(mid, lo.y + px(49)), ink, entry.code, 0.5f, 1.5f);
    if (state.hovered)
      ImGui::SetTooltip("%s  F%d", entry.name, static_cast<int>(entry.tab) + 1);
    x += wide + px(6);
  }
  return x - px(6);
}

// In a network game the chip of one's own name opens the list of the players, and under the name
// is the time that is left.
void drawSeat(UiState &ui, const std::string &name, ImU32 light, float left, float right) {
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const bool timed = ui.net.secondsLeft >= 0;
  const int seconds = std::max(0, ui.net.secondsLeft), rest = seconds % 60;
  const std::string clock =
      std::to_string(seconds / 60) + (rest < 10 ? ":0" : ":") + std::to_string(rest);
  const float need =
      std::max(width(Face::kBold, 20, name) + px(50), px(118) + (timed ? px(52) : 0.0f));
  const ImVec2 lo(right - std::clamp(need, px(96), std::max(px(96), right - left)), px(10)),
      hi(right, px(kTopHeight - 11));
  const auto state = hit("Players", lo, hi);
  piece(
      draw,
      state.held          ? Piece::kButtonDown
          : state.hovered ? Piece::kButtonHot
                          : Piece::kButton,
      lo,
      hi);
  const ImU32 ink = colours().button;
  const float one = lo.y + px(20), two = lo.y + px(44);
  lamp(draw, ImVec2(lo.x + px(18), one), 15, light);
  fitText(draw, Face::kBold, 20, ImVec2(lo.x + px(34), one), ink, name, hi.x - lo.x - px(42));
  text(draw, Face::kBody, 18, ImVec2(lo.x + px(12), two), ink, "Players");
  if (timed) {
    const bool soon = seconds < 60;
    text(
        draw,
        Face::kFigures,
        19,
        ImVec2(hi.x - px(12), two),
        soon && std::fmod(ImGui::GetTime(), 1.0) < 0.5 ? fade(ink, 0.35f) : ink,
        clock,
        1);
  }
  if (state.pressed)
    ui.modal = Modal::Players;
  if (state.hovered)
    ImGui::SetTooltip("%s", timed ? (name + "\nTime left " + clock).c_str() : name.c_str());
}

// Who is playing: a press opens the choice when several people play at this computer.
void drawPlayerChip(
    const game::Game &game,
    UiState &ui,
    const q::TopBar &bar,
    float left,
    float right) {
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const auto &c = colours();
  const auto &setups = game.playerSetups();
  const std::string &name = setups[ui.player].name;
  // A name of several words goes on two lines when it is too long for one.
  const float full = width(Face::kBold, 21, name), room = std::max(px(28), right - left);
  const bool two = full * 0.85f + px(42) > room && name.find(' ') != std::string::npos;
  const float wide = std::clamp(full + px(42), px(28), room), edge = px(two ? 12 : 22);
  const ImVec2 lo(right - wide, edge), hi(right, px(kTopHeight) - edge);
  const auto state = hit("##playerchip", lo, hi, bar.humanPlayers.size() > 1);
  if (state.hovered)
    piece(draw, Piece::kSeg, lo, hi);
  lamp(
      draw, ImVec2(lo.x + px(14), (lo.y + hi.y) * 0.5f), 17, playerColour(setups[ui.player].color));
  if (two)
    wrapped(
        draw,
        Face::kBold,
        20,
        ImVec2(lo.x + px(32), (lo.y + hi.y) * 0.5f - px(12)),
        c.ink,
        name,
        wide - px(36),
        px(24),
        0,
        2);
  else if (wide > px(80))
    fitText(
        draw,
        Face::kBold,
        21,
        ImVec2(lo.x + px(32), (lo.y + hi.y) * 0.5f),
        c.ink,
        name,
        wide - px(36));
  else if (state.hovered)
    ImGui::SetTooltip("%s", name.c_str());
  if (state.pressed)
    ImGui::OpenPopup("##playerchoice");
  constexpr float kRow = 46;
  Box body;
  if (!beginSmall(
          "##playerchoice",
          "Who plays",
          Icon::kCrew,
          320,
          50 + 14 + static_cast<float>(bar.humanPlayers.size()) * kRow,
          body))
    return;
  draw = ImGui::GetWindowDrawList();
  float y = body.lo.y;
  for (const auto player : bar.humanPlayers) {
    const ImVec2 a(body.lo.x, y), b(body.hi.x, y + px(kRow - 6));
    const bool chosen = player == ui.player;
    const auto row = hit(setups[player].name + "##player" + std::to_string(player), a, b);
    piece(draw, chosen ? Piece::kTileOn : row.hovered ? Piece::kTileHot : Piece::kTile, a, b);
    lamp(draw, ImVec2(a.x + px(20), (a.y + b.y) * 0.5f), 17, playerColour(setups[player].color));
    fitText(
        draw,
        Face::kBold,
        20,
        ImVec2(a.x + px(38), (a.y + b.y) * 0.5f),
        chosen ? c.accent : c.glass,
        setups[player].name,
        b.x - a.x - px(50));
    if (row.pressed) {
      showPlayer(game, ui, player);
      ImGui::CloseCurrentPopup();
    }
    y += px(kRow);
  }
  endSmall();
}

void drawBar(const game::Game &game, UiState &ui, const q::TopBar &bar, bool network) {
  const ImVec2 size = ImGui::GetIO().DisplaySize;
  beginFixed("##topbar", {ImVec2(0, 0), ImVec2(size.x, px(kTopHeight))});
  ImDrawList *draw = ImGui::GetWindowDrawList();
  draw->PushClipRectFullScreen();
  piece(draw, Piece::kBar, ImVec2(-px(8), 0), ImVec2(size.x + px(8), px(kTopHeight)));
  const float mark = drawMark(draw);
  const bool narrow = size.x < px(1800);
  const float tabs = drawTabs(bar, ui, narrow ? mark + px(24) : px(160), px(narrow ? 72 : 88));

  const float a = px(10), b = px(kTopHeight - 11);
  float right = size.x - px(14);
  const float next = px(narrow ? 214 : 240), cash = px(narrow ? 212 : 236),
              when = px(narrow ? 262 : 292);
  if (primary(
          network ? "End Quarter" : "Next Quarter",
          ImVec2(right - next, a),
          ImVec2(right, b),
          mayEndQuarter(ui, bar),
          Icon::kNext))
    ui.modal = Modal::ConfirmQuarter; // asks first; only Yes there ends the turn
  right -= next + px(12);
  cashDisplay(
      draw,
      ImVec2(right - cash, a),
      ImVec2(right, b),
      money(bar.cash),
      delta(bar.cashDelta),
      bar.cashDelta.ticks() < 0);
  right -= cash + px(10);
  // The settlement has already stepped the quarter past the last one played.
  const bool ended = bar.phase == game::Phase::kMissionEnd;
  dateDisplay(
      draw,
      ImVec2(right - when, a),
      ImVec2(right, b),
      date(bar.date),
      ended ? bar.quarter - 1U : bar.quarter,
      bar.quarterLimit,
      ended);
  right -= when + px(14);

  const auto &setups = game.playerSetups();
  if (ui.player < setups.size()) {
    if (network)
      drawSeat(
          ui, setups[ui.player].name, playerColour(setups[ui.player].color), tabs + px(12), right);
    else
      drawPlayerChip(game, ui, bar, tabs + px(12), right);
  }
  draw->PopClipRect();
  ImGui::End();
}

// The foot: what the game last said, and the things needed now and then.
void drawFoot(UiState &ui, Intents &out, bool network) {
  const ImVec2 size = ImGui::GetIO().DisplaySize;
  const auto &c = colours();
  const float top = size.y - px(kFootHeight), mid = top + px(kFootHeight) * 0.5f;
  beginFixed("##statusbar", {ImVec2(0, top), size});
  ImDrawList *draw = ImGui::GetWindowDrawList();
  draw->PushClipRectFullScreen();
  piece(draw, Piece::kFoot, ImVec2(-px(8), top), ImVec2(size.x + px(8), size.y));
  float x = size.x - px(12);
  const auto foot = [&](const char *label, Icon mark, float wide) {
    x -= px(wide);
    const bool pressed =
        button(label, ImVec2(x, top + px(5)), ImVec2(x + px(wide), size.y - px(4)), true, mark, 18);
    x -= px(8);
    return pressed;
  };
  if (foot("Main Menu##foot", Icon::kExit, 164))
    requestMainMenu(ui);
  if ((!network || ui.net.host) && foot("Save Game", Icon::kSave, 154)) {
    forgetLeave(ui); // an ordinary save, also while an earlier save and go is not finished
    out.list.push_back(SaveRequested{});
  }
  if (foot("Encyclopedia", Icon::kBook, 182))
    ui.modal = Modal::Encyclopedia;
  if (foot("News", Icon::kNews, 104)) { // the View menu's EOS News (69 00): from item 1
    ui.modal = Modal::News;
    ui.newsItem = 0;
  }
  if (foot("Options", Icon::kGear, 126))
    openOptions(ui);
  // The hint of the keys gives way to what the game last said.
  const std::string hint = skinKeys(true);
  const float hintWide = width(Face::kBody, 17, hint);
  const float said = ui.status.empty() ? 0.0f : width(Face::kBody, 20, ui.status);
  const bool hinted = hintWide + px(24) <= x && (said == 0.0f || said <= x - px(74) - hintWide);
  if (hinted)
    text(draw, Face::kBody, 17, ImVec2(x - px(12), mid), c.dim, hint, 1);
  if (!ui.status.empty()) {
    icon(draw, Icon::kAlert, ImVec2(px(26), mid), 20, c.warn);
    fitText(
        draw,
        Face::kBody,
        20,
        ImVec2(px(46), mid),
        c.ink,
        ui.status,
        x - px(58) - (hinted ? hintWide + px(16) : 0.0f));
  }
  draw->PopClipRect();
  ImGui::End();
}

} // namespace

void drawTopBar(const game::Game &game, UiState &ui, Intents &out) {
  const bool network = ui.net.phase != NetPhase::Off;
  if (network)
    ui.player = ui.net.seat < 4 ? ui.net.seat : 0; // no other seat is played here
  const auto bar = q::topBar(game, ui.player);
  if (ui.tab == Tab::Shuttles && !bar.rules.shuttles)
    ui.tab = Tab::Stations;
  handleKeys(game, ui);
  drawBar(game, ui, bar, network);
  drawFoot(ui, out, network);
  drawEndQuarter(game, ui, out, bar);
  drawConfirmQuit(game, ui, out, bar);
  drawConfirmLeave(game, ui, out);
  drawPlayersModal(game, ui);
  if (ui.titleDue) {
    ui.titleDue = false;
    out.list.push_back(BackToTitle{});
  }
}

} // namespace eos::frontend
