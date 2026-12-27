// The Stations page (P11 T9, 3.6): the player's stations as cards at the left, the chosen one over
// its planet in the view, and at the right what it is built from.
#include "StationBuilder.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <numeric>
#include <optional>
#include <string>
#include <vector>

#include "../../app/GameSession.hpp"
#include "../../game/GameConstants.hpp"
#include "../../game/construction/Construction.hpp"
#include "../../game/queries/Advanced.hpp"
#include "../../game/queries/Modules.hpp"
#include "../../game/queries/Stations.hpp"
#include "../Format.hpp"
#include "../skin/Shell.hpp"
#include "Exhibit.hpp"
#include "Parts.hpp"
#include "StationCargo.hpp"
#include "StationDialogs.hpp"
#include "StationGrid.hpp"
#include "StationModules.hpp"
#include "imgui.h"
#include "imgui_internal.h"

namespace eos::frontend {

namespace {

namespace q = eos::game::queries;
using namespace skin;
using game::construction::built_from_cargo;

const q::StationInfo *findStation(const std::vector<q::StationInfo> &list, std::size_t index) {
  for (const auto &info : list) {
    if (info.index == index)
      return &info;
  }
  return nullptr;
}

// "Low Earth Orbit", "The Moon", "Mars", "Europa, Jupiter".
std::string whereText(const q::StationInfo &info) {
  if (info.location.empty() || info.location == info.planetName)
    return info.planetName;
  if (info.location == "Low " + info.planetName)
    return info.location + " Orbit";
  return info.planetName == "Earth" ? info.location : info.location + ", " + info.planetName;
}

// A station's name can be changed with a right click on its card.
constexpr const char *kRename = "##rename";

void drawRename(UiState &ui, Intents &out) {
  Box body;
  if (!beginSmall(kRename, "Station name", Icon::kPencil, 420, 172, body))
    return;
  const auto &c = colours();
  ImDrawList *draw = ImGui::GetWindowDrawList();
  std::array<char, model::Station::kNameMax + 1> buffer{};
  ui.renameText.copy(buffer.data(), model::Station::kNameMax);
  const float count = px(58), keys = px(46), gap = px(8);
  bool entered = false;
  {
    const FieldRim rim;
    ImGui::SetCursorScreenPos(body.lo);
    ImGui::SetNextItemWidth(body.w() - count);
    if (ui.renameFocus) {
      ImGui::SetKeyboardFocusHere();
      ui.renameFocus = false;
    }
    entered = ImGui::InputText(
        "##renamefield",
        buffer.data(),
        buffer.size(),
        ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_AutoSelectAll);
  }
  ui.renameText = buffer.data();
  text(
      draw,
      Face::kFigures,
      19,
      ImVec2(body.hi.x - px(2), body.lo.y + ImGui::GetFrameHeight() * 0.5f),
      ui.renameText.empty() ? c.warn : c.dim,
      std::to_string(ui.renameText.size()) + "/" + std::to_string(model::Station::kNameMax),
      1);
  const float mid = std::round(body.mid().x), top = body.hi.y - keys;
  const bool ok = button(
      "OK##rename",
      ImVec2(body.lo.x, top),
      ImVec2(mid - gap * 0.5f, body.hi.y),
      !ui.renameText.empty(),
      Icon::kCheck);
  const bool cancel =
      button("Cancel##rename", ImVec2(mid + gap * 0.5f, top), body.hi, true, Icon::kCross);
  // Esc keeps the name. The popup is closed here rather than left to keyboard navigation, which an
  // application may leave off.
  if (ImGui::IsKeyPressed(ImGuiKey_Escape, false) || cancel) {
    ImGui::CloseCurrentPopup();
  } else if (entered || ok) {
    out.list.push_back(renameStation(ui.player, ui.renameStation, ui.renameText));
    ImGui::CloseCurrentPopup();
  }
  endSmall();
}

constexpr float kCardHeight = 164.0f;

// How far the building of such a station is.
std::vector<q::TypeProgress> buildProgress(const q::ClassInfo &info) {
  std::vector<q::TypeProgress> progress;
  if (info.build) {
    progress.push_back(
        {"Cargo",
         std::min<unsigned>(info.build->delivered, info.build->needed),
         info.build->needed});
    if (info.build->oreNeeded != 0)
      progress.push_back(
          {"Ore",
           std::min<unsigned>(info.ore ? *info.ore : 0U, info.build->oreNeeded),
           info.build->oreNeeded});
  }
  return progress;
}

float cardHeight(const q::StationInfo &info) {
  return !built_from_cargo(info.classCode)               ? kCardHeight
      : info.classCode == kColonyClass && !info.complete ? 137.0f
                                                         : 110.0f;
}

void drawCard(const game::Game &game, UiState &ui, const q::StationInfo &info, float wide) {
  const auto &c = colours();
  const ImVec2 lo = ImGui::GetCursorScreenPos(), hi(lo.x + wide, lo.y + px(cardHeight(info)));
  const std::string name = app::stationLabel(game, info.index);
  const auto state =
      hit(name + "  " + info.className + "###station:" + std::to_string(info.index), lo, hi);
  if (state.pressed && info.index != ui.station) {
    ui.station = info.index;
    ui.cell = UiState::kNoCell;
    ui.module.reset();
  }
  if (info.index == ui.station && ui.stationListed != ui.station) { // chosen, by whatever way
    ui.stationListed = ui.station;
    ImGui::ScrollToItem(ImGuiScrollFlags_KeepVisibleEdgeY);
  }
  if (ImGui::IsItemClicked(ImGuiMouseButton_Right)) {
    ui.renameStation = info.index;
    ui.renameText = name;
    ui.renameFocus = true;
    ImGui::OpenPopup(kRename);
  }
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const bool chosen = info.index == ui.station;
  piece(draw, chosen ? Piece::kCardOn : Piece::kCard, lo, hi);
  if (state.hovered && !chosen)
    draw->AddRectFilled(
        ImVec2(lo.x + 2, lo.y + 2), ImVec2(hi.x - 2, hi.y - 2), fade(c.accent, 0.08f), px(4));
  const float x = lo.x + px(16), right = hi.x - px(15);
  const std::string type = upper(info.className);
  const float typeWide = width(Face::kBold, 17, type);
  text(
      draw, Face::kBold, 17, ImVec2(right, lo.y + px(25)), chosen ? c.accent : c.glassDim, type, 1);
  if (state.hovered &&
      ImGui::IsMouseHoveringRect(
          ImVec2(right - typeWide - px(6), lo.y + px(10)), ImVec2(right + px(6), lo.y + px(40))))
    typeTip(info.classCode);
  fitText(
      draw,
      Face::kHead,
      25,
      ImVec2(x, lo.y + px(25)),
      c.glass,
      name,
      right - x - typeWide - px(12));
  const float where = lo.y + px(54);
  icon(draw, Icon::kOrbit, ImVec2(x + px(10), where), 21, c.glassDim);
  const std::string crew = std::to_string(info.crew);
  const float crewWide = width(Face::kFigures, 20, crew);
  if (!built_from_cargo(info.classCode)) {
    text(draw, Face::kFigures, 20, ImVec2(right, where), c.glass, crew, 1);
    icon(draw, Icon::kCrew, ImVec2(right - crewWide - px(14), where), 18, c.glassDim);
  }
  fitText(
      draw,
      Face::kBody,
      19,
      ImVec2(x + px(28), where),
      c.glassDim,
      whereText(info),
      right - x - crewWide - px(62));
  if (built_from_cargo(info.classCode)) {
    float y = lo.y + px(85);
    if (info.complete) {
      icon(draw, Icon::kCheck, ImVec2(x + px(10), y), 18, c.goodGlass);
      text(draw, Face::kBold, 17, ImVec2(x + px(28), y), c.goodGlass, "COMPLETE");
      return;
    }
    const auto cls = q::classInfo(game, info.index);
    for (const auto &part : cls ? buildProgress(*cls) : std::vector<q::TypeProgress>{}) {
      icon(
          draw,
          part.name == "Ore" ? Icon::kMaterials : Icon::kCommerce,
          ImVec2(x + px(10), y),
          18,
          c.glassDim);
      text(draw, Face::kBold, 17, ImVec2(x + px(28), y), c.glassDim, upper(part.name));
      bar(draw,
          ImVec2(x + px(98), y - px(7)),
          ImVec2(right - px(86), y + px(7)),
          part.needed == 0 ? 0.0f : static_cast<float>(part.have) / static_cast<float>(part.needed),
          c.accent);
      text(
          draw,
          Face::kFigures,
          20,
          ImVec2(right, y),
          c.glass,
          std::to_string(part.have) + "/" + std::to_string(part.needed),
          1);
      y += px(27);
    }
    return;
  }
  struct Line {
    const char *name;
    Icon icon;
    const q::SupportLine *line;
  };
  const Line lines[] = {
      {"LIFE", Icon::kLife, &info.life},
      {"GALLEY", Icon::kGalley, &info.galleyGym},
      {"POWER", Icon::kPower, &info.power}};
  float y = lo.y + px(85);
  for (const auto &line : lines) {
    const bool shortage = line.line->use > line.line->have;
    const ImU32 mark = shortage ? c.badGlass : c.glassDim;
    icon(draw, line.icon, ImVec2(x + px(10), y), 18, mark);
    text(draw, Face::kBold, 17, ImVec2(x + px(28), y), mark, line.name);
    gauge(
        draw,
        ImVec2(x + px(98), y - px(7)),
        ImVec2(right - px(86), y + px(7)),
        line.line->use,
        line.line->have);
    text(
        draw,
        Face::kFigures,
        20,
        ImVec2(right, y),
        shortage ? mark : c.glass,
        std::to_string(line.line->use) + "/" + std::to_string(line.line->have),
        1);
    y += px(27);
  }
}

// `top` is where the inside of the panel begins, below its heading.
void drawList(
    const game::Game &game,
    UiState &ui,
    Intents &out,
    const std::vector<q::StationInfo> &list,
    const Box &box,
    float top) {
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const auto &c = colours();
  const float in = px(14);
  const float glow = px(8); // the light round the chosen card
  beginRegion(
      "##stationlist",
      {ImVec2(box.lo.x + in - glow, top - px(4)), ImVec2(box.hi.x - in + glow, box.hi.y - px(98))});
  ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, px(8)));
  ImGui::Dummy(ImVec2(1, px(2)));
  for (const auto &info : list) {
    ImGui::SetCursorPosX(glow);
    drawCard(game, ui, info, ImGui::GetContentRegionAvail().x - glow);
  }
  ImGui::PopStyleVar();
  drawRename(ui, out);
  ImGui::EndChild();
  std::string classes;
  for (const auto &row : q::stationsByClass(game, ui.player)) {
    if (row.count != 0)
      classes += (classes.empty() ? "" : "  /  ") + std::to_string(row.count) + " " + row.className;
  }
  if (width(Face::kBody, 18, classes) * 0.8f >
      box.w() - 2 * in - px(8)) // too many sorts to be told
    classes = std::to_string(list.size()) + " stations";
  fitText(
      draw,
      Face::kBody,
      18,
      ImVec2(box.lo.x + in + px(4), box.hi.y - px(80)),
      c.dim,
      classes.empty() ? "Right click a name to change it" : classes,
      box.w() - 2 * in - px(8));
  if (button(
          "New Station",
          ImVec2(box.lo.x + in, box.hi.y - px(62)),
          ImVec2(box.hi.x - in, box.hi.y - px(15)),
          true,
          Icon::kPlus,
          21)) {
    ui.modal = Modal::NewStation;
    ui.newStationClass = 0;
    ui.newStationPlanet = game::constants::kNewStationPlanet;
    ui.newStationBody = game::constants::kNewStationBody;
  }
}

// The name of the station and what it is becoming. On a plate, or straight on the open view.
void drawHead(
    const game::Game &game,
    UiState &ui,
    const q::StationInfo &info,
    const std::optional<q::ClassInfo> &cls,
    const Scene &scene) {
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const auto &c = colours();
  sceneHead(scene);
  const Box &box = scene.head;
  const bool plate = !scene.consoles;
  const ImU32 ink = plate ? c.ink : c.glass, dim = plate ? c.dim : fade(c.glass, 0.72f);
  const float x = box.lo.x + px(20), first = box.lo.y + px(24), second = box.lo.y + px(53);
  const std::string name = upper(app::stationLabel(game, info.index));
  std::string line = cls ? cls->className : info.className;
  line += info.complete ? ", complete" : "";
  if (cls)
    line += ", since " + date(cls->startDate);
  float right = box.hi.x - px(14);
  // What there is to do with the station as a whole.
  const bool ofCargo = cls && cls->build;
  const bool travels = cls && cls->cargoliner,
             changes = cls && !travels && (ofCargo ? typeOpen(*cls) : cls->classCode == 0);
  const std::string caption = travels ? "Flight Plan"
      : changes                       ? "Change Type"
      : cls && !ofCargo               ? "Details"
                                      : "";
  if (!caption.empty()) {
    const float wide = caption == "Details" ? px(108) : px(150);
    if (button(
            caption,
            ImVec2(right - wide, box.lo.y + px(17)),
            ImVec2(right, box.hi.y - px(17)),
            true,
            Icon::kNone,
            20)) {
      if (travels) {
        openFlight(ui, *cls);
      } else if (changes) {
        ui.newStationClass = cls->classCode;
        ui.newStationPlanet = cls->location.planet;
        ui.newStationBody = cls->location.body;
        ui.modal = Modal::ChangeStation;
      } else {
        ui.modal = Modal::StationType;
      }
    }
    right -= wide + px(18);
  }
  // The types it has modules for, or its cargo; two above each other, as many as there is room for.
  const auto types = !cls ? std::vector<q::TypeProgress>{}
      : cls->build        ? (cls->complete ? std::vector<q::TypeProgress>{} : buildProgress(*cls))
                          : cls->types;
  const float names =
      std::max(width(Face::kHead, 30, name, 1), width(Face::kBody, 19, line)) + px(26);
  float label = 0, digits = 0; // the widest name and figure
  const auto figure = [](const q::TypeProgress &type) {
    return std::to_string(type.have) + "/" + std::to_string(type.needed);
  };
  for (const auto &type : types) {
    label = std::max(label, std::min(width(Face::kBody, 18, type.name), px(144)));
    digits = std::max(digits, width(Face::kFigures, 19, figure(type)) + px(10));
  }
  const float each = label + px(8 + 70 + 18) + digits;
  const std::size_t rows = 2, count = types.size();
  const auto columns = std::min(
      (count + rows - 1) / rows,
      static_cast<std::size_t>(std::max(0.0f, (right - x - names) / each)));
  right -= static_cast<float>(columns) * each;
  for (std::size_t i = 0; i < std::min(count, columns * rows); ++i) {
    const auto &type = types[i];
    const float at = right + static_cast<float>(i / rows) * each,
                y = i % rows == 0 ? first : second;
    fitText(draw, Face::kBody, 18, ImVec2(at, y), dim, type.name, label);
    bar(draw,
        ImVec2(at + label + px(8), y - px(7)),
        ImVec2(at + label + px(78), y + px(7)),
        type.needed == 0 ? 0.0f : static_cast<float>(type.have) / static_cast<float>(type.needed),
        type.have >= type.needed ? c.goodGlass : c.accent);
    text(draw, Face::kFigures, 19, ImVec2(at + label + px(78) + digits, y), ink, figure(type), 1);
    if (type.code != 0 && ImGui::IsWindowHovered() &&
        ImGui::IsMouseHoveringRect(
            ImVec2(at, y - px(13)), ImVec2(at + label + px(78) + digits, y + px(13))))
      typeTip(type.code);
  }
  fitText(draw, Face::kHead, 30, ImVec2(x, first), ink, name, right - x - px(12), 0, 1);
  fitText(draw, Face::kBody, 19, ImVec2(x, second), dim, line, right - x - px(12));
}

} // namespace

void drawStationBuilder(const game::Game &game, UiState &ui, Intents &out) {
  const auto list = q::stations(game, ui.player);
  if (ui.stationsBeforeLaunch) {
    if (game.state().stations.size() > *ui.stationsBeforeLaunch) {
      ui.station = game.state().stations.size() - 1;
      ui.cell = UiState::kNoCell;
      ui.module.reset();
    }
    ui.stationsBeforeLaunch.reset();
  }
  if (!list.empty() && findStation(list, ui.station) == nullptr) {
    ui.station = list.front().index;
    ui.cell = UiState::kNoCell;
    ui.module.reset();
  }
  const auto modules = q::catalogue(game, ui.player);
  const auto cells = list.empty() ? std::vector<q::GridCell>() : q::grid(game, ui.station);

  const auto info = list.empty() ? std::nullopt : q::classInfo(game, ui.station);

  const auto *station = findStation(list, ui.station);
  const auto place =
      station != nullptr ? placeOf(station->planet, station->body) : Place::kLagrange;
  const Scene page = beginScene("##stations", place, 404, 484, 78);
  const Box scene{ImVec2(page.view.lo.x, page.head.hi.y + page.gap), page.view.hi};
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const bool ofCargo = info && info->build;
  if (ofCargo)
    drawCargoPicture(draw, *info, scene);
  if (station != nullptr && !page.consoles && look() == Look::kMissionControl)
    piece(draw, Piece::kWindow, scene.lo, scene.hi);
  if (!ofCargo && cells.size() == 144)
    drawStationGrid(game, ui, out, cells, modules, page, scene);
  sceneSides(page);
  if (station)
    drawHead(game, ui, *station, info, page);

  // Over the whole screen the list is no longer than its cards, so that the planet shows below it.
  Box cards = page.left;
  if (!page.consoles)
    cards.hi.y = std::min(
        cards.hi.y,
        cards.lo.y + px(54 + 104) +
            std::accumulate(list.begin(), list.end(), 0.0f, [](float sum, const auto &one) {
              return sum + px(cardHeight(one) + 8);
            }));
  drawList(game, ui, out, list, cards, scenePart(page, cards, "Stations", Icon::kStation));
  if (ofCargo)
    drawCargoSide(game, ui, out, *info, modules, page);
  else
    drawModuleSide(game, ui, out, cells, modules, page);
  endScene();

  drawNewStationModal(game, ui, out);
  drawStationTypeModal(game, ui, out);
  drawFlightModal(game, ui, out);
}

} // namespace eos::frontend
