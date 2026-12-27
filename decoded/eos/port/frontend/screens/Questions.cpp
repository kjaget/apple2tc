#include "Questions.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "../../game/queries/QuarterEnd.hpp"
#include "../../game/queries/Standings.hpp"
#include "../Format.hpp"
#include "../skin/Shell.hpp"
#include "../skin/Skin.hpp"
#include "../skin/Stage.hpp"
#include "Parts.hpp"
#include "TopBar.hpp"
#include "imgui.h"

namespace eos::frontend {

namespace {

namespace q = eos::game::queries;
using namespace skin;

// What a page says before the quarter ends.
struct Report {
  const TabEntry *tab;
  bool hold;
  std::string words;
};

std::string several(std::size_t count, const char *one, const char *more = nullptr) {
  return std::to_string(count) + " " +
      (count == 1            ? std::string(one)
           : more != nullptr ? std::string(more)
                             : std::string(one) + "s");
}

std::string placeWords(const game::Game &game, std::size_t player) {
  const auto ranking = q::ranking(game);
  const auto goal = q::missionGoal(game);
  const auto own = std::find_if(
      ranking.begin(), ranking.end(), [&](const auto &r) { return r.standing.player == player; });
  if (own == ranking.end())
    return "No place in the ranking";
  constexpr const char *kPlaces[] = {"1st", "2nd", "3rd", "4th"};
  const std::string place = std::string(kPlaces[std::min<std::size_t>(own->place, 4) - 1]) +
      " of " + std::to_string(ranking.size());
  const unsigned want = goal.missionGoal != 0 ? goal.missionGoal : goal.techGoal,
                 have = goal.missionGoal != 0 ? own->standing.mission : own->standing.tech;
  if (want != 0) {
    const std::string points = std::to_string(have) + " of " + std::to_string(want) +
        (goal.missionGoal != 0 ? " mission points" : " technology points");
    return ranking.size() < 2 ? points : points + ", " + place;
  }
  if (ranking.size() < 2)
    return several(own->standing.total, "point");
  if (own != ranking.begin()) {
    const auto behind = -own->gap;
    return place +
        (behind <= 0 ? ", level with "
                     : ", " + several(static_cast<std::size_t>(behind), "point") + " behind ") +
        ranking.front().standing.name;
  }
  const auto ahead = -ranking[1].gap;
  return place +
      (ahead <= 0 ? ", level with "
                  : ", " + several(static_cast<std::size_t>(ahead), "point") + " ahead of ") +
      ranking[1].standing.name;
}

std::vector<Report>
reports(const game::Game &game, const UiState &ui, const q::QuarterEnd &end, bool shuttles) {
  std::vector<Report> list;
  for (const auto &tab : kTabs) {
    Report report{&tab, false, {}};
    switch (tab.tab) {
    case Tab::Stations:
      report.hold = end.stations == 0;
      report.words = end.stations == 0
          ? std::string("Nothing is built yet")
          : several(end.stations, "station") + ", " + several(end.modules, "module") + " at work" +
              (end.off == 0 ? std::string() : ", " + std::to_string(end.off) + " switched off");
      break;
    case Tab::Balance:
      report.hold = end.loan.ticks() != 0;
      report.words = end.loan.ticks() != 0
          ? "About " + money(end.loan) + " short of the costs. That would become a loan."
          : end.expenses.ticks() <= 0
          ? std::string("Nothing to pay")
          : end.expenses.format() + " to pay, " + money(end.cash) + " in cash";
      break;
    case Tab::Commerce:
      report.words = end.selling == 0 ? std::string("No module sells anything")
                                      : several(end.selling, "module sells", "modules sell") +
              ", about " + money(end.income) + " comes in" +
              (end.newTypes == 0 ? std::string()
                                 : ", " + several(end.newTypes, "new type") + " estimated");
      break;
    case Tab::Research:
      report.words =
          end.labs == 0 ? std::string("No lab is at work") : several(end.labs, "lab") + " at work";
      break;
    case Tab::Probes:
      report.words = end.probes == 0 ? std::string("No probe on its way")
          : end.probesArriving != 0
          ? several(end.probesArriving, "probe arrives", "probes arrive") +
              (end.probes > end.probesArriving
                   ? ", " + std::to_string(end.probes - end.probesArriving) + " more on the way"
                   : std::string())
          : several(end.probes, "probe") + " on the way";
      break;
    case Tab::Standings:
      report.words = placeWords(game, ui.player);
      break;
    case Tab::Shuttles:
      if (!shuttles)
        continue;
      report.hold = end.lost != 0;
      report.words = end.lost != 0 ? several(end.lost, "module") + " on the shuttles not placed. " +
              (end.lost == 1 ? "It is" : "They are") + " lost."
          : end.arriving != 0 ? several(end.arriving, "module arrives", "modules arrive") +
              (end.freeTons != 0 ? ", " + several(end.freeTons, "ton") + " free on the way up"
                                 : std::string())
          : end.freeTons != 0 ? "Nothing on the way up, " + several(end.freeTons, "ton") + " free"
                              : std::string("Nothing on the way up");
      break;
    }
    list.push_back(std::move(report));
  }
  return list;
}

} // namespace

void drawEndQuarter(const game::Game &game, UiState &ui, Intents &out, const q::TopBar &bar) {
  const std::size_t rows = bar.rules.shuttles ? 7 : 6;
  const float high = 46.0f;
  Box body;
  if (!beginDialog(
          "##confirmQuarter",
          "Go / no go",
          Icon::kNext,
          900,
          34 + 24 + 63 + 14 + static_cast<float>(rows) * high + 16 + 74 + 22,
          ui.modal == Modal::ConfirmQuarter,
          body))
    return;
  if (ImGui::IsWindowAppearing())
    ui.quarterAsked = ImGui::GetTime();
  const auto &c = colours();
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const auto end = q::quarterEnd(game, ui.player);
  const auto list = reports(game, ui, end, bar.rules.shuttles);

  // The quarter that ends and the one that comes, and how many are ready.
  const float tall = px(63), arrow = px(46), side = px(196),
              wide = std::floor((body.w() - arrow - side - px(12)) * 0.5f), top = body.lo.y;
  dateDisplay(
      draw,
      ImVec2(body.lo.x, top),
      ImVec2(body.lo.x + wide, top + tall),
      date(bar.date),
      bar.quarter,
      bar.quarterLimit,
      false);
  icon(draw, Icon::kNext, ImVec2(body.lo.x + wide + arrow * 0.5f, top + tall * 0.5f), 28, c.ink);
  const ImVec2 lo(body.lo.x + wide + arrow, top), hi(lo.x + wide, top + tall);
  if (end.last) {
    piece(draw, Piece::kInset, lo, hi);
    fitText(
        draw,
        Face::kReadout,
        24,
        ImVec2((lo.x + hi.x) * 0.5f, lo.y + px(23)),
        c.money,
        "MISSION ENDS",
        hi.x - lo.x - px(20),
        0.5f);
    text(
        draw,
        Face::kBody,
        18,
        ImVec2((lo.x + hi.x) * 0.5f, lo.y + px(47)),
        c.glassDim,
        "This is its last quarter",
        0.5f);
  } else {
    dateDisplay(
        draw,
        lo,
        hi,
        date(q::dateOf(static_cast<std::uint8_t>(std::min(255, bar.quarter + 1)))),
        bar.quarter + 1U,
        bar.quarterLimit,
        false);
  }
  // The pages report one after the other.
  const std::size_t heard = still()
      ? list.size()
      : static_cast<std::size_t>(std::max(0.0, (ImGui::GetTime() - ui.quarterAsked) / 0.07));
  std::size_t go = 0;
  for (std::size_t i = 0; i < std::min(heard, list.size()); ++i)
    go += list[i].hold ? 0U : 1U;
  const bool all = go == list.size();
  figure(
      draw,
      {ImVec2(body.hi.x - side, top), ImVec2(body.hi.x, top + tall)},
      "READY",
      std::to_string(go) + " of " + std::to_string(list.size()),
      all ? c.goodGlass : c.money);

  const Box board{
      ImVec2(body.lo.x, top + tall + px(14)),
      ImVec2(body.hi.x, top + tall + px(14 + 8) + static_cast<float>(list.size()) * px(high))};
  piece(draw, Piece::kInset, board.lo, board.hi);
  for (std::size_t i = 0; i < list.size(); ++i) {
    const auto &report = list[i];
    const Box row{
        ImVec2(board.lo.x + px(5), board.lo.y + px(4) + static_cast<float>(i) * px(high)),
        ImVec2(board.hi.x - px(5), board.lo.y + px(4) + static_cast<float>(i + 1) * px(high))};
    const auto state = hit(std::string(report.tab->name) + "##report", row.lo, row.hi);
    if (state.hovered)
      draw->AddRectFilled(row.lo, row.hi, fade(c.accent, 0.13f), px(3));
    if (i != 0)
      draw->AddRectFilled(
          ImVec2(row.lo.x + px(10), row.lo.y),
          ImVec2(row.hi.x - px(10), row.lo.y + 1.0f),
          fade(c.glassDim, 0.22f));
    if (state.pressed) { // to see to it
      ui.tab = report.tab->tab;
      ui.modal = Modal::None;
    }
    const bool told = i < heard;
    const float y = std::round(row.mid().y);
    const ImU32 light = report.hold ? c.money : c.goodGlass;
    icon(
        draw,
        report.tab->icon,
        ImVec2(row.lo.x + px(28), y),
        26,
        told && report.hold ? c.money : c.glassDim);
    text(draw, Face::kHead, 22, ImVec2(row.lo.x + px(54), y), c.glass, report.tab->code, 0, 1.5f);
    const float at = row.lo.x + px(122), end2 = row.hi.x - px(112);
    if (told) {
      const float beat = report.hold && !still()
          ? 0.55f + 0.45f * std::sin(static_cast<float>(ImGui::GetTime()) * 5.0f)
          : 1.0f;
      fitText(
          draw,
          Face::kBody,
          20,
          ImVec2(at, y),
          report.hold ? c.money : c.glass,
          report.words,
          end2 - at);
      lamp(draw, ImVec2(row.hi.x - px(94), y), 19, fade(light, beat));
      text(
          draw,
          Face::kHead,
          21,
          ImVec2(row.hi.x - px(68), y),
          light,
          report.hold ? "HOLD" : "GO",
          0,
          1.5f);
    }
  }

  const float foot = body.hi.y, keys = foot - px(58);
  text(
      draw,
      Face::kHead,
      27,
      ImVec2(body.lo.x + px(4), keys + px(18)),
      c.ink,
      "End this quarter?",
      0,
      0.5f);
  text(
      draw,
      Face::kBody,
      18,
      ImVec2(body.lo.x + px(4), keys + px(46)),
      c.dim,
      "Press a report to go to its page.");
  const bool cancel = button(
      "Cancel",
      ImVec2(body.hi.x - px(214 + 12 + 156), keys),
      ImVec2(body.hi.x - px(214 + 12), foot),
      true,
      Icon::kCross);
  const bool yes =
      primary("Yes", ImVec2(body.hi.x - px(214), keys), ImVec2(body.hi.x, foot), true, Icon::kNext);
  // Enter means Yes, but for somebody who goes from key to key with the keyboard.
  const bool enter = !ImGui::IsWindowAppearing() && !ImGui::GetIO().NavVisible &&
      (ImGui::IsKeyPressed(ImGuiKey_Enter, false) ||
       ImGui::IsKeyPressed(ImGuiKey_KeypadEnter, false));
  if (yes || enter) {
    // In a network game the list of the players shows who is still playing.
    ui.modal = ui.net.phase == NetPhase::Off ? Modal::None : Modal::Players;
    out.list.push_back(nextQuarter());
  } else if (cancel) {
    ui.modal = Modal::None;
  }
  endDialog();
}

namespace {

// A sign in a ring at the left, and at its right the question with what there is to know. Returns
// the upper edge of the keys.
float questionPart(
    ImDrawList *draw,
    const Box &body,
    skin::Icon sign,
    ImU32 light,
    const std::string &question,
    const std::vector<std::string> &notes) {
  const auto &c = colours();
  const float keys = body.hi.y - px(54);
  const Box plate{body.lo, ImVec2(body.hi.x, keys - px(16))};
  piece(draw, Piece::kInset, plate.lo, plate.hi);
  const float ring = std::min(px(96), plate.h() - px(28)), x = plate.lo.x + px(24) + ring + px(26),
              room = plate.hi.x - x - px(16);
  emblem(
      draw, sign, ImVec2(plate.lo.x + px(24) + ring * 0.5f, plate.mid().y), ring / scale(), light);
  float lines = 0;
  for (const auto &note : notes)
    lines += static_cast<float>(wrapped(nullptr, Face::kBody, 20, ImVec2(), 0, note, room, 0));
  float y = plate.mid().y - (lines * px(27) + px(6)) * 0.5f;
  fitText(draw, Face::kHead, 28, ImVec2(x, y), c.glass, question, room, 0, 0.5f);
  y += px(36);
  for (const auto &note : notes) {
    y += static_cast<float>(
             wrapped(draw, Face::kBody, 20, ImVec2(x, y), c.glassDim, note, room, px(27))) *
        px(27);
  }
  return keys;
}

} // namespace

void drawConfirmQuit(const game::Game &game, UiState &ui, Intents &out, const q::TopBar &bar) {
  Box body;
  const bool quit = ui.leaveTo == LeaveTo::Program;
  if (!beginDialog(
          "##confirmQuit",
          quit ? "Quit" : "Main Menu",
          Icon::kExit,
          780,
          312,
          ui.modal == Modal::ConfirmQuit,
          body))
    return;
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const float keys = questionPart(
      draw,
      body,
      Icon::kExit,
      kBreakLight,
      quit ? "Quit the game?" : "Leave this game?",
      {date(bar.date) + ", quarter " + std::to_string(bar.quarter) +
           (bar.quarterLimit != 0 ? " of " + std::to_string(bar.quarterLimit) : "") + ".",
       "What is not saved is lost."});
  const float gap = px(12), save = px(250), without = px(286);
  if (primary(
          quit ? "Save and Quit" : "Save and Leave",
          ImVec2(body.hi.x - save, keys),
          body.hi,
          true,
          Icon::kSave)) {
    beginSaveAndLeave(ui);
    out.list.push_back(SaveRequested{});
  }
  if (button(
          quit ? "Quit without saving" : "Leave without saving",
          ImVec2(body.hi.x - save - gap - without, keys),
          ImVec2(body.hi.x - save - gap, body.hi.y),
          true,
          Icon::kExit))
    leaveWithoutSaving(ui);
  if (button(
          "Cancel",
          ImVec2(body.lo.x, keys),
          ImVec2(body.hi.x - save - without - 2 * gap, body.hi.y),
          true,
          Icon::kCross))
    closeTopModal(ui, game);
  endDialog();
}

void drawConfirmLeave(const game::Game &game, UiState &ui, Intents &out) {
  Box body;
  if (!beginDialog(
          "##confirmLeave",
          "Network game",
          Icon::kDish,
          780,
          312,
          ui.modal == Modal::ConfirmLeave,
          body))
    return;
  ImDrawList *draw = ImGui::GetWindowDrawList();
  std::vector<std::string> notes{
      "The others play on. Join again with the same address and code, and you have your seat back."};
  if (ui.net.host)
    notes = {
        "This ends the game for everybody.",
        "It is saved by itself. Save and Leave also saves it to a file you choose."};
  const float keys = questionPart(
      draw,
      body,
      Icon::kDish,
      ui.net.host ? kSpendLight : kBreakLight,
      "Leave the network game?",
      notes);
  const float gap = px(12), other = px(180);
  if (ui.net.host) {
    const float save = px(250);
    if (primary("Save and Leave", ImVec2(body.hi.x - save, keys), body.hi, true, Icon::kSave)) {
      beginSaveAndLeave(ui);
      out.list.push_back(SaveRequested{});
    }
    if (button(
            "Leave",
            ImVec2(body.hi.x - save - gap - other, keys),
            ImVec2(body.hi.x - save - gap, body.hi.y),
            true,
            Icon::kExit))
      leaveNetworkGame(ui);
    if (button(
            "Cancel",
            ImVec2(body.lo.x, keys),
            ImVec2(body.lo.x + other, body.hi.y),
            true,
            Icon::kCross))
      closeTopModal(ui, game);
  } else {
    const float wide = px(214);
    if (primary("Leave", ImVec2(body.hi.x - wide, keys), body.hi, true, Icon::kExit))
      leaveNetworkGame(ui);
    if (button(
            "Cancel",
            ImVec2(body.hi.x - wide - gap - other, keys),
            ImVec2(body.hi.x - wide - gap, body.hi.y),
            true,
            Icon::kCross))
      closeTopModal(ui, game);
  }
  endDialog();
}

} // namespace eos::frontend
