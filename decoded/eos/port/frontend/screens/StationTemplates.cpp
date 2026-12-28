#include "StationTemplates.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>
#include <utility>

#include "../../app/GameSession.hpp"
#include "../Format.hpp"
#include "../skin/Shell.hpp"
#include "NameDialog.hpp"
#include "StationGrid.hpp"
#include "StationModules.hpp"
#include "imgui.h"
#include "imgui_internal.h"

namespace eos::frontend {

namespace {

namespace q = eos::game::queries;
using namespace skin;

constexpr const char *kKeep = "##keeptemplate", *kRename = "##renametemplate",
                     *kDelete = "##deletetemplate";
constexpr float kRow = 84.0f;

std::string counted(std::size_t count, const char *what) {
  return std::to_string(count) + " " + what + (count == 1 ? "" : "s");
}

// "Energy Platform needs Energy A 30, you have A 00".
std::string missing(const q::ModuleInfo &info) {
  if (!info.need) // never so: every other module can be had
    return info.name + " cannot be placed";
  return info.name + " needs " + needText(*info.need) + ", you have " +
      levelText(info.need->levelLetter, info.need->levelProgress);
}

// "9 modules, 231.0 MCr", to know which one it is.
std::string summary(const game::Game &game, const UiState &ui, const q::Blueprint &blueprint) {
  return counted(blueprint.size(), "module") + ", " +
      money(q::blueprintTotals(game, ui.player, blueprint).price) + " MCr";
}

void openName(UiState &ui, const char *dialog, const std::string &name) {
  ui.templateText = name;
  ui.templateFocus = true;
  ImGui::OpenPopup(dialog);
}

void drawRow(
    const game::Game &game,
    UiState &ui,
    const std::vector<q::ModuleInfo> &modules,
    const StationTemplate &one,
    std::size_t number,
    float wide) {
  const auto &c = colours();
  const ImVec2 lo = ImGui::GetCursorScreenPos(), hi(lo.x + wide, lo.y + px(kRow));
  const auto state = hit(one.name + "###template:" + std::to_string(number), lo, hi);
  if (state.pressed) {
    clearStationChoice(ui);
    ui.chosenTemplate = one.name;
  }
  const bool chosen = ui.chosenTemplate == one.name;
  if (ui.templateSought == one.name) {
    ui.templateSought.clear();
    ImGui::ScrollToItem(ImGuiScrollFlags_KeepVisibleEdgeY);
  }
  if (!ImGui::IsRectVisible(lo, hi)) // most of a long list
    return;
  ImDrawList *draw = ImGui::GetWindowDrawList();
  piece(draw, chosen ? Piece::kTileOn : state.hovered ? Piece::kTileHot : Piece::kTile, lo, hi);
  drawBlueprint(
      draw,
      game,
      one.blueprint,
      {ImVec2(lo.x + px(8), lo.y + px(7)), ImVec2(lo.x + px(122), hi.y - px(7))},
      20);
  const auto totals = q::blueprintTotals(game, ui.player, one.blueprint);
  const bool shuttles = game.ruleFlags().shuttles;
  const float x = lo.x + px(134), right = hi.x - px(12), first = lo.y + px(28),
              second = lo.y + px(58);
  fitText(draw, Face::kBold, 21, ImVec2(x, first), c.glass, one.name, right - x);
  // With Shuttles the modules were paid for when they were loaded.
  const auto &cash = game.state().players[ui.player].cash;
  text(
      draw,
      Face::kFigures,
      22,
      ImVec2(x, second),
      !shuttles && totals.price > cash ? c.badGlass : c.money,
      money(totals.price));
  const std::string note = shuttles
      ? std::to_string(totals.ready) + " of " + std::to_string(one.blueprint.size()) + " ready"
      : counted(one.blueprint.size(), "module");
  text(draw, Face::kBody, 18, ImVec2(right, second), c.glassDim, note, 1);
  if (totals.locked && *totals.locked < modules.size()) {
    icon(
        draw,
        Icon::kLock,
        ImVec2(right - width(Face::kBody, 18, note) - px(16), second),
        17,
        c.glassDim);
    if (state.hovered)
      ImGui::SetTooltip("%s", missing(modules[*totals.locked]).c_str());
  }
}

// The key that keeps the station as a template, and its dialog.
void drawKeep(const game::Game &game, UiState &ui, const Box &box) {
  const auto blueprint = q::blueprintOf(game, ui.station);
  const bool full = ui.templates.size() >= kTemplates;
  if (button("Save This Station##template", box.lo, box.hi, !blueprint.empty(), Icon::kSave, 21)) {
    if (const auto check = q::checkBlueprint(game, blueprint); !check)
      ui.status = check.reason;
    else
      openName(ui, kKeep, templateName(app::stationLabel(game, ui.station)));
  }
  if (blueprint.empty() && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
    ImGui::SetTooltip("Nothing is built here yet");

  const std::string name = templateName(ui.templateText);
  const bool there = templateNamed(ui.templates, name) != nullptr;
  const NameDialog dialog{
      kKeep,
      "Save as a template",
      Icon::kSave,
      kTemplateName,
      there      ? "It takes the place of the one with this name"
          : full ? "No more than " + std::to_string(kTemplates) + " can be kept"
                 : summary(game, ui, blueprint),
      there || !full};
  if (askName(dialog, ui.templateText, ui.templateFocus) && !name.empty()) {
    changeTemplates(ui, KeepTemplate{{name, blueprint}});
    ui.templateSought = name;
  }
}

// `what`: the summary of the chosen one.
void drawRename(UiState &ui, const std::string &what) {
  const std::string name = templateName(ui.templateText);
  const bool taken = name != ui.chosenTemplate && templateNamed(ui.templates, name) != nullptr;
  const NameDialog dialog{
      kRename,
      "Template name",
      Icon::kPencil,
      kTemplateName,
      taken ? "There is another one with this name" : what,
      !taken};
  if (askName(dialog, ui.templateText, ui.templateFocus) && !name.empty())
    changeTemplates(ui, RenameTemplate{ui.chosenTemplate, name});
}

void drawDelete(UiState &ui, const std::string &what) {
  Box body;
  if (!beginSmall(kDelete, "Delete this template?", Icon::kCross, 420, 176, body))
    return;
  const auto &c = colours();
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const float x = body.lo.x + px(2), mid = std::round(body.mid().x), top = body.hi.y - px(46);
  fitText(draw, Face::kBold, 21, ImVec2(x, body.lo.y + px(12)), c.ink, ui.chosenTemplate, body.w());
  fitText(draw, Face::kBody, 18, ImVec2(x, body.lo.y + px(38)), c.dim, what, body.w());
  const bool gone = button(
      "Delete" + std::string(kDelete),
      ImVec2(body.lo.x, top),
      ImVec2(mid - px(4), body.hi.y),
      true,
      Icon::kCheck);
  const bool stays = button(
      "Cancel" + std::string(kDelete), ImVec2(mid + px(4), top), body.hi, true, Icon::kCross);
  if (gone)
    changeTemplates(ui, DeleteTemplate{std::exchange(ui.chosenTemplate, {})});
  if (gone || stays || ImGui::IsKeyPressed(ImGuiKey_Escape, false))
    ImGui::CloseCurrentPopup();
  endSmall();
}

// What the line under the figures says, and whether it is why nothing can be placed.
struct Note {
  std::string text;
  bool bad;
};
Note noteOf(
    const game::Game &game,
    const q::BlueprintPlan &plan,
    const std::vector<q::ModuleInfo> &modules) {
  if (plan.locked && *plan.locked < modules.size())
    return {missing(modules[*plan.locked]), true};
  if (plan.there == plan.modules.size() && plan.places.empty() && plan.switches.empty())
    return {plan.check.reason, false};
  if (!plan.check)
    return {plan.check.reason + (plan.elsewhere ? ". Try another place on the grid" : ""), true};
  std::string text;
  const auto add = [&](const std::string &part) { text += (text.empty() ? "" : ". ") + part; };
  if (plan.there != 0)
    add(counted(plan.there, "module") + (plan.there == 1 ? " is" : " are") + " here already");
  if (plan.waiting != 0)
    add(std::to_string(plan.placed) + " of " + std::to_string(plan.placed + plan.waiting) +
        " can be placed now, the others when they arrive");
  if (plan.off != 0)
    add(counted(plan.off, "module") + (plan.off == 1 ? " stays" : " stay") + " switched off");
  if (text.empty())
    text = game.ruleFlags().shuttles ? "All its modules are ready on shuttles"
                                     : "Press a place on the grid, or place it where it is shown";
  return {text, false};
}

} // namespace

void placeTemplate(UiState &ui, Intents &out, const q::BlueprintPlan &plan) {
  if (!plan.check) {
    ui.status = plan.check.reason;
    return;
  }
  for (const auto &command : plan.places)
    add(out, Intent{game::Command{command}});
  for (const auto &command : plan.switches)
    add(out, Intent{game::Command{command}});
  ui.chosenTemplate.clear(); // it would be in the way of what comes next
}

void drawTemplateList(
    const game::Game &game,
    UiState &ui,
    const std::vector<q::ModuleInfo> &modules,
    const Box &box,
    float top) {
  const auto &c = colours();
  const float in = px(14), foot = box.hi.y - px(62);
  if (ui.templates.empty()) {
    wrapped(
        ImGui::GetWindowDrawList(),
        Face::kBody,
        20,
        ImVec2(box.mid().x, top + px(30)),
        c.dim,
        "Save a station here and place its modules on another one in one step. "
        "Templates are kept from game to game.",
        box.w() - 2 * in - px(24),
        px(28),
        0.5f);
  } else {
    beginRegion("##templates", {ImVec2(box.lo.x + in, top), ImVec2(box.hi.x - in, foot - px(10))});
    const float wide = ImGui::GetWindowWidth() - ImGui::GetStyle().ScrollbarSize - px(6);
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, px(6)));
    for (std::size_t i = 0; i < ui.templates.size(); ++i)
      drawRow(game, ui, modules, ui.templates[i], i, wide);
    ImGui::PopStyleVar();
    ImGui::EndChild();
  }
  drawKeep(game, ui, {ImVec2(box.lo.x + in, foot), ImVec2(box.hi.x - in, box.hi.y - px(15))});
}

void drawTemplateInspector(
    const game::Game &game,
    UiState &ui,
    Intents &out,
    const q::BlueprintPlan &plan,
    const std::vector<q::ModuleInfo> &modules,
    const Scene &scene,
    const Box &box) {
  const auto *chosen = templateNamed(ui.templates, ui.chosenTemplate);
  if (chosen == nullptr)
    return;
  const auto &c = colours();
  const bool shuttles = game.ruleFlags().shuttles;
  const auto totals = q::blueprintTotals(game, ui.player, chosen->blueprint);
  const auto space = inspectorHead(
      scene,
      box,
      {chosen->name,
       static_cast<int>(totals.crew),
       totals.life,
       totals.galleyGym,
       totals.power,
       static_cast<int>(totals.tons),
       {{{"BUY", money(shuttles ? totals.price : plan.toPay), c.money},
         {"TO OPERATE", money(totals.opCost), c.glass},
         {"MODULES", std::to_string(chosen->blueprint.size()), c.goodGlass}}}});
  ImDrawList *draw = ImGui::GetWindowDrawList();
  drawBlueprint(
      draw,
      game,
      chosen->blueprint,
      {ImVec2(space.bay.lo.x + px(10), space.bay.lo.y + px(10)),
       ImVec2(space.bay.hi.x - px(10), space.bay.hi.y - px(10))},
      24);
  const float left = space.left, right = space.right, keys = px(46), gap = px(6);
  const auto note = noteOf(game, plan, modules);
  wrapped(
      draw,
      Face::kBody,
      19,
      ImVec2(left + px(2), space.y),
      note.bad ? c.bad : c.dim,
      note.text,
      right - left - px(4),
      px(24),
      0,
      2);
  const float y = space.y + px(46), side = px(112);
  if (primary(
          "Place Template",
          ImVec2(left, y),
          ImVec2(right - 2 * (side + gap), y + keys),
          plan.check.allowed))
    placeTemplate(ui, out, plan);
  if (button(
          "Rename##template",
          ImVec2(right - 2 * side - gap, y),
          ImVec2(right - side - gap, y + keys),
          true,
          Icon::kPencil,
          19))
    openName(ui, kRename, chosen->name);
  if (button(
          "Delete##template",
          ImVec2(right - side, y),
          ImVec2(right, y + keys),
          true,
          Icon::kCross,
          19))
    ImGui::OpenPopup(kDelete);
  const auto what = summary(game, ui, chosen->blueprint);
  drawRename(ui, what); // from here on `chosen` may be gone
  drawDelete(ui, what);
}

} // namespace eos::frontend
