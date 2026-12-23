// Station information above the grid (P11 T9; T24: advanced stations and Cargoliners).
#include "StationPanel.hpp"

#include <algorithm>
#include <cstdint>
#include <string>

#include "../../app/GameSession.hpp"
#include "../../game/GameConstants.hpp"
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

std::string moduleLabel(const game::Game &game, std::size_t module) {
  const auto name = q::moduleName(game, module);
  return name.empty() ? "Module " + std::to_string(module) : name;
}

void tooltip(const std::string &reason) {
  if (!reason.empty() && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
    ImGui::SetTooltip("%s", reason.c_str());
}

// The name of a class of the ore chain, for a count of its stations.
std::string oreStations(std::uint8_t code, std::size_t count) {
  return q::stationClassName(code) + (count == 1 ? "" : "s");
}

// What this station does with ore, and the chain of its planet.
void drawOre(
    const game::Game &game,
    std::size_t player,
    std::size_t station,
    const std::string &planetName,
    const q::ClassInfo &info) {
  if (!info.ore)
    return;
  const auto chain = q::oreChain(game, player, info.location.planet);
  const std::string held = std::to_string(*info.ore);
  // A Space Colony that needs modules only, or waits for another, gets no forecast below.
  bool waits = false;
  if (info.classCode == 0x0E) {
    if (!info.complete && chain.colony) {
      // The state counts on past what a colony needs; the panel does not.
      const auto needed = chain.colony->needed;
      const std::string of = "Ore " + std::to_string(std::min(*info.ore, needed)) + " of " +
          std::to_string(needed) + ". ";
      const bool full = *info.ore >= needed;
      const bool first = chain.colony->station == game.state().stations[station].id;
      waits = full || !first;
      imgui::wrappedText(
          of +
          (full        ? "It still needs modules."
               : first ? "It collects ore while it is being built."
                       : "Another Space Colony here gets all the ore until it is complete."));
    }
  } else {
    imgui::text(
        info.classCode == 0x14       ? "Digs 1 unit of ore per quarter."
            : info.classCode == 0x0B ? "Catches 1 unit per quarter."
                                     : "Works up to 4 units per quarter.");
    imgui::text("Last quarter: " + held);
  }

  std::string stages;
  for (const auto &stage : chain.stages)
    stages += (stages.empty() ? "" : ", ") + std::to_string(stage.stations) + " " +
        oreStations(stage.classCode, stage.stations) + " (" + std::to_string(stage.perQuarter) +
        ")";
  imgui::wrappedText("Ore chain at " + planetName + ": " + stages);
  if (!chain.colony) {
    imgui::wrappedText("No Space Colony is being built here: the ore is lost.");
  } else if (!waits) {
    const auto &colony = *chain.colony;
    const std::string needed = std::to_string(colony.needed);
    std::string text = "The colony gets " + std::to_string(chain.perQuarter) +
        (chain.perQuarter == 1 ? " unit" : " units") + " per quarter";
    if (colony.ore >= colony.needed)
      text = "The colony has its " + needed + " units";
    else if (colony.quartersLeft)
      text += "; " + std::to_string(*colony.quartersLeft) + " more " +
          (*colony.quartersLeft == 1 ? "quarter" : "quarters") + " to " + needed;
    imgui::wrappedText(text + ".");
  }
  std::string held_up;
  for (const auto code : chain.bottleneck)
    held_up += (held_up.empty() ? "" : ", ") + q::stationClassName(code);
  if (!held_up.empty())
    imgui::wrappedText("Held up by: " + held_up);
}

// The class progress lines: one per cargo module the class takes.
void drawProgress(const game::Game &game, const UiState &ui, const q::ClassInfo &info) {
  for (const auto &line : info.cargo) {
    if (line.needed == 0)
      continue;
    imgui::text(
        "Delivered: " + moduleLabel(game, line.module) + " " + std::to_string(line.delivered) +
        " of " + std::to_string(line.needed));
  }
  if (info.fuel)
    imgui::text("Fuel: " + std::to_string(*info.fuel));
}

// The type of the station. The modules decide it on a modular station, which can only become a
// Cargoliner (and back). An empty station, or an advanced one with nothing delivered, can still
// change between Free Form and the advanced types.
void drawType(UiState &ui, Intents &out, const q::ClassInfo &info) {
  const auto choose = [&](std::uint8_t code) {
    out.list.push_back(chooseClass(ui.player, ui.station, code));
  };
  const auto choiceOf = [&](std::uint8_t code) {
    return std::find_if(info.classChoices.begin(), info.classChoices.end(), [&](const auto &c) {
      return c.code == code;
    });
  };
  constexpr std::uint8_t kLiner = 7, kModular = game::constants::kModularClassFlag;
  if (info.classCode >= kModular || info.classCode == kLiner) {
    std::string types;
    for (const auto &type : info.types)
      types += (types.empty() ? "" : ",  ") + type.name + " " + std::to_string(type.have) +
          " of " + std::to_string(type.needed);
    if (!types.empty())
      imgui::wrappedText("Active modules: " + types);
    const bool liner = info.classCode == kLiner;
    const auto choice = choiceOf(liner ? kModular : kLiner);
    if (choice == info.classChoices.end())
      return;
    if (imgui::button(liner ? "Stop being a Cargoliner" : "Make it a Cargoliner", choice->allowed))
      choose(choice->code);
    tooltip(choice->reason);
    return;
  }
  const auto offered = [&](const q::ClassChoice &choice) {
    return choice.code != kLiner && choice.code < kModular;
  };
  if (std::none_of(info.classChoices.begin(), info.classChoices.end(), [&](const auto &choice) {
        return offered(choice) && choice.allowed && choice.code != info.classCode;
      }))
    return; // fixed
  if (imgui::button("Change Type"))
    ImGui::OpenPopup("##changetype");
  if (!ImGui::BeginPopup("##changetype"))
    return;
  for (const auto &choice : info.classChoices) {
    if (!offered(choice))
      continue;
    if (choice.code == 8)
      imgui::heading("Advanced");
    ImGui::BeginDisabled(!choice.allowed);
    const bool pressed = imgui::selectable(
        choice.name + "##class" + std::to_string(choice.code), choice.code == info.classCode);
    ImGui::EndDisabled();
    tooltip(choice.reason);
    if (pressed && choice.allowed) {
      choose(choice.code);
      ImGui::CloseCurrentPopup();
    }
  }
  ImGui::EndPopup();
}

// Deliver: the selected cargo module (ui.deliverModule when the class takes it, else the first).
void drawDeliver(const game::Game &game, UiState &ui, Intents &out, const q::ClassInfo &info) {
  if (info.deliverable.empty())
    return;
  const q::DeliverableModule *chosen = &info.deliverable.front();
  for (const auto &candidate : info.deliverable) {
    if (ui.deliverModule && *ui.deliverModule == candidate.module)
      chosen = &candidate;
  }
  imgui::text("Deliver to this station:");
  for (const auto &candidate : info.deliverable) {
    const std::string label = moduleLabel(game, candidate.module) + "  " + money(candidate.price) +
        " MCr, ready " + std::to_string(candidate.readyStock) + "##deliver" +
        std::to_string(candidate.module);
    if (imgui::selectable(label, &candidate == chosen))
      ui.deliverModule = candidate.module;
  }
  const bool shuttles = game.ruleFlags().shuttles;
  const bool fromStock = shuttles || chosen->readyStock > 0;
  const game::Deliver command{ui.player, ui.station, chosen->module, fromStock};
  const auto check = game.checkDeliver(command);
  if (imgui::button("Deliver", check.allowed))
    out.list.push_back(deliver(ui.player, ui.station, chosen->module, fromStock));
  tooltip(check.reason);
  ImGui::SameLine();
  imgui::text(
      fromStock ? "from ready stock (" + std::to_string(chosen->readyStock) + ")"
                : "price " + money(chosen->price) + " MCr");
  if (shuttles && chosen->readyStock == 0)
    imgui::wrappedText(kShuttleSourceHint);

  // Move: an incomplete advanced station with nothing delivered changes place.
  const auto targets = q::launchTargets(game);
  const q::LaunchTarget *spot = nullptr;
  for (const auto &target : targets) {
    if (target.planet == ui.movePlanet && target.body == ui.moveLocation)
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
        ui.movePlanet = target.planet;
        ui.moveLocation = target.body;
      }
    }
    ImGui::EndCombo();
  }
  ImGui::SameLine();
  const game::MoveStation move{
      ui.player,
      ui.station,
      static_cast<std::uint8_t>(ui.moveLocation),
      static_cast<std::uint8_t>(ui.movePlanet)};
  const auto moveCheck = game.checkMoveStation(move);
  if (imgui::button("Move", spot != nullptr && moveCheck.allowed))
    out.list.push_back(moveStation(ui.player, ui.station, ui.movePlanet, move.location));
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
  const auto planetNames = q::planetNames(game);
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
      open = ImGui::TreeNodeEx(
          ((destination.planet < planetNames.size()
                ? planetNames[destination.planet]
                : "Planet " + std::to_string(destination.planet)) +
           "###destplanet" + std::to_string(destination.planet))
              .c_str(),
          ImGuiTreeNodeFlags_DefaultOpen);
    }
    const bool isSelected =
        ui.cargoPlanet == destination.planet && ui.cargoBody == destination.body;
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
      ui.cargoPlanet = destination.planet;
      ui.cargoBody = destination.body;
      selected = &destination;
    }
  }
  if (open)
    ImGui::TreePop();
  ImGui::EndChild();
  game::LaunchCargoliner command{ui.player, ui.station, ui.cargoPlanet, ui.cargoBody};
  const auto check = selected ? game.checkLaunchCargoliner(command)
                              : game::CommandCheck{false, "Choose a destination"};
  if (imgui::button("Launch", check.allowed))
    out.list.push_back(launchCargoliner(ui.player, ui.station, ui.cargoPlanet, ui.cargoBody));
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
    imgui::valueRow("Type", info->className);
    imgui::notPorted("Start date");
    imgui::text(
        "Orbiting: " + (info->location.empty() ? std::string("--") : info->location) + " / " +
        info->planetName);
    imgui::valueRow("Crew", std::to_string(info->crew));
    return;
  }
  imgui::valueRow("Type", cls->className + (cls->complete ? " (complete)" : ""));
  imgui::valueRow("Start date", date(cls->startDate));
  imgui::text(
      "Orbiting: " + (cls->location.name.empty() ? std::string("--") : cls->location.name) + " / " +
      info->planetName);
  imgui::valueRow("Crew", std::to_string(info->crew));
  drawProgress(game, ui, *cls);
  drawOre(game, ui.player, ui.station, info->planetName, *cls);
  drawType(ui, out, *cls);
  drawDeliver(game, ui, out, *cls);
  drawCargoliner(game, ui, out, *cls);
}

} // namespace eos::frontend
