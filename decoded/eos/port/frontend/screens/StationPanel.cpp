// Station information above the grid (P11 T9; T24: advanced stations and Cargoliners).
#include "StationPanel.hpp"

#include <map>
#include <string>

#include "../../app/GameSession.hpp"
#include "../../game/queries/Advanced.hpp"
#include "../../game/queries/Modules.hpp"
#include "../../game/queries/Probes.hpp"
#include "../../game/queries/Stations.hpp"
#include "../../game/queries/TopBar.hpp"
#include "../Format.hpp"
#include "../imgui/Widgets.hpp"

namespace eos::frontend {

namespace {

namespace q = eos::game::queries;

std::string moduleNameOf(const game::Game &game, std::size_t player, std::size_t module) {
  for (const auto &info : q::catalogue(game, player)) {
    if (info.id == module)
      return info.name;
  }
  return "Module " + std::to_string(module);
}

void tooltip(const std::string &reason) {
  if (!reason.empty() && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
    ImGui::SetTooltip("%s", reason.c_str());
}

// The class progress lines: one per cargo module the class takes, and the ore.
void drawProgress(const game::Game &game, const UiState &ui, const q::ClassInfo &info) {
  for (const auto &line : info.cargo) {
    if (line.needed == 0)
      continue;
    imgui::text(
        "Delivered: " + moduleNameOf(game, ui.player, line.module) + " " +
        std::to_string(line.delivered) + " of " + std::to_string(line.needed));
  }
  if (info.ore)
    imgui::text("Ore: " + std::to_string(*info.ore));
  if (info.fuel)
    imgui::text("Fuel: " + std::to_string(*info.fuel));
}

void drawClassChooser(const game::Game &game, UiState &ui, Intents &out, const q::ClassInfo &info) {
  if (imgui::button("New Class"))
    ImGui::OpenPopup("##newclass");
  ImGui::SameLine();
  imgui::text(info.className);
  if (!ImGui::BeginPopup("##newclass"))
    return;
  for (const auto &choice : info.classChoices) {
    const std::string label = choice.name + "##class" + std::to_string(choice.code);
    ImGui::BeginDisabled(!choice.allowed);
    const bool pressed = imgui::selectable(label, choice.code == info.classCode);
    ImGui::EndDisabled();
    tooltip(choice.reason);
    if (pressed && choice.allowed) {
      out.list.push_back(chooseClass(ui.player, ui.station, choice.code));
      ImGui::CloseCurrentPopup();
    }
  }
  ImGui::EndPopup();
  (void)game;
}

// Deliver: the selected cargo module (ui.module when the class takes it, else the first).
void drawDeliver(const game::Game &game, UiState &ui, Intents &out, const q::ClassInfo &info) {
  if (info.deliverable.empty())
    return;
  const q::DeliverableModule *chosen = &info.deliverable.front();
  for (const auto &candidate : info.deliverable) {
    if (ui.module && *ui.module == candidate.module)
      chosen = &candidate;
  }
  imgui::text("Deliver to this station:");
  for (const auto &candidate : info.deliverable) {
    const std::string label = moduleNameOf(game, ui.player, candidate.module) + "  " +
        money(candidate.price) + " MCr, ready " + std::to_string(candidate.readyStock) +
        "##deliver" + std::to_string(candidate.module);
    if (imgui::selectable(label, &candidate == chosen))
      ui.module = candidate.module;
  }
  const bool fromStock = chosen->readyStock > 0;
  const game::Deliver command{ui.player, ui.station, chosen->module, fromStock};
  const auto check = q::canDeliver(game, command);
  if (imgui::button("Deliver", check.allowed))
    out.list.push_back(deliver(ui.player, ui.station, chosen->module, fromStock));
  tooltip(check.reason);
  ImGui::SameLine();
  imgui::text(
      fromStock ? "from ready stock (" + std::to_string(chosen->readyStock) + ")"
                : "price " + money(chosen->price) + " MCr");

  // Move: an incomplete advanced station with nothing delivered changes place.
  const auto targets = q::launchTargets(game, ui.player);
  const q::LaunchTarget *spot = nullptr;
  for (const auto &target : targets) {
    if (target.planet == ui.newStationPlanet && target.body == ui.newStationBody)
      spot = &target;
  }
  ImGui::SetNextItemWidth(180.0f);
  if (ImGui::BeginCombo(
          "##movelocation",
          spot ? (spot->planetName + " / " + spot->name).c_str() : "Choose a place")) {
    for (const auto &target : targets) {
      const bool selected = &target == spot;
      if (ImGui::Selectable(
              (target.planetName + " / " + target.name + "##move" + std::to_string(target.planet) +
               ":" + std::to_string(target.body))
                  .c_str(),
              selected)) {
        ui.newStationPlanet = target.planet;
        ui.newStationBody = target.body;
      }
    }
    ImGui::EndCombo();
  }
  ImGui::SameLine();
  const game::MoveStation move{
      ui.player,
      ui.station,
      static_cast<std::uint8_t>(ui.newStationBody),
      static_cast<std::uint8_t>(ui.newStationPlanet)};
  const auto moveCheck = q::canMoveStation(game, move);
  if (imgui::button("Move", spot != nullptr && moveCheck.allowed))
    out.list.push_back(moveStation(ui.player, ui.station, ui.newStationPlanet, move.location));
  tooltip(moveCheck.reason);
}

void drawCargoliner(const game::Game &game, UiState &ui, Intents &out, const q::ClassInfo &info) {
  if (!info.cargoliner)
    return;
  const auto &liner = *info.cargoliner;
  if (info.fuelCost)
    imgui::text("Fuel to leave this place: " + std::to_string(*info.fuelCost));
  if (liner.state == q::LinerState::kInFlight) {
    if (liner.arrival) {
      const auto quarter = q::topBar(game, ui.player).quarter;
      imgui::text(
          "In flight, arrives " +
          date(q::dateOf(static_cast<std::uint8_t>(quarter + *liner.arrival))));
    } else {
      imgui::notPorted("In flight, arrival");
    }
    return;
  }
  std::map<std::size_t, std::string> planetNames;
  for (const auto &target : q::launchTargets(game, ui.player))
    planetNames[target.planet] = target.planetName;
  const q::FlightDestination *selected = nullptr;
  imgui::text("Destination");
  ImGui::BeginChild("##destinations", ImVec2(0.0f, 110.0f), ImGuiChildFlags_Borders);
  std::size_t shown = 99;
  bool open = false;
  for (const auto &destination : liner.destinations) {
    if (destination.planet != shown) {
      if (open)
        ImGui::TreePop();
      shown = destination.planet;
      const auto found = planetNames.find(destination.planet);
      open = ImGui::TreeNodeEx(
          ((found != planetNames.end() ? found->second
                                       : "Planet " + std::to_string(destination.planet)) +
           "###destplanet" + std::to_string(destination.planet))
              .c_str(),
          ImGuiTreeNodeFlags_DefaultOpen);
    }
    const bool isSelected =
        ui.probePlanet == destination.planet && ui.probeBody == destination.body;
    if (isSelected)
      selected = &destination;
    if (!open)
      continue;
    std::string text = destination.name + "  fuel ";
    text += info.fuelCost ? std::to_string(*info.fuelCost) : std::string("--");
    text += destination.eta ? "  ETA " + std::to_string(*destination.eta) + " Q" : "  ETA --";
    ImGui::BeginDisabled(!destination.allowed);
    const bool pressed = imgui::selectable(
        text + "##dest:" + std::to_string(destination.planet) + ":" +
            std::to_string(destination.body),
        isSelected);
    ImGui::EndDisabled();
    tooltip(destination.reason);
    if (pressed && destination.allowed) {
      ui.probePlanet = destination.planet;
      ui.probeBody = destination.body;
      selected = &destination;
    }
  }
  if (open)
    ImGui::TreePop();
  ImGui::EndChild();
  game::LaunchCargoliner command{ui.player, ui.station, ui.probePlanet, ui.probeBody};
  const auto check =
      selected ? q::canLaunchCargoliner(game, command) : q::Check{false, "Choose a destination"};
  if (imgui::button("Launch", check.allowed))
    out.list.push_back(launchCargoliner(ui.player, ui.station, ui.probePlanet, ui.probeBody));
  tooltip(check.reason);
}

} // namespace

void drawStationPanel(const game::Game &game, UiState &ui, Intents &out) {
  const auto list = q::stations(game, ui.player);
  const q::StationInfo *info = nullptr;
  for (const auto &candidate : list) {
    if (candidate.index == ui.station)
      info = &candidate;
  }
  if (info == nullptr) {
    imgui::text("No station");
    return;
  }
  imgui::valueRow("Station", app::stationLabel(game, info->index));
  const auto cls = q::classInfo(game, info->index);
  if (!cls) {
    imgui::valueRow("Class", info->className);
    imgui::notPorted("Start date");
    imgui::text(
        "Orbiting: " + (info->location.empty() ? std::string("--") : info->location) + " / " +
        info->planetName);
    imgui::valueRow("Crew", std::to_string(info->crew));
    return;
  }
  imgui::valueRow("Class", cls->className + (cls->complete ? " (complete)" : ""));
  imgui::valueRow("Start date", date(cls->startDate));
  imgui::text(
      "Orbiting: " + (cls->location.name.empty() ? std::string("--") : cls->location.name) + " / " +
      info->planetName);
  imgui::valueRow("Crew", std::to_string(info->crew));
  drawProgress(game, ui, *cls);
  drawClassChooser(game, ui, out, *cls);
  drawDeliver(game, ui, out, *cls);
  drawCargoliner(game, ui, out, *cls);
}

} // namespace eos::frontend
