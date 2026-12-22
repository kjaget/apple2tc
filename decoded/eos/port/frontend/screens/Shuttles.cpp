// Shuttles screen, headless (P11 T13, 3.6 "F7 Shuttles"). Shown only when the Shuttles rule
// is on (D12). Every number comes from game::queries; the load is a game::Command.
#include "Shuttles.hpp"

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "../../game/queries/Modules.hpp"
#include "../../game/queries/Shuttles.hpp"
#include "../Format.hpp"
#include "../Intents.hpp"
#include "../imgui/Widgets.hpp"
#include "imgui.h"

namespace eos::frontend {

namespace {

namespace q = eos::game::queries;

constexpr float kBarsHeight = 84.0f + 28.0f; // TopBar.cpp: top bar and status line
constexpr ImGuiWindowFlags kFixedWindow = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
    ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings |
    ImGuiWindowFlags_NoBringToFrontOnFocus;

// A load of one module type onto a shuttle mission (LegalActionKind::kLoadMission:
// subject = the vehicle record, module = the module type). The Intents helper list of
// P11 3.5 has no such helper; this builds the same kind of command.
game::Command loadModule(std::size_t player, std::size_t vehicle, std::size_t module) {
  game::LegalAction a;
  a.kind = game::LegalActionKind::kLoadMission;
  a.player = player;
  a.subject = vehicle;
  a.module = module;
  return game::Command{a};
}

const q::ModuleInfo *findModule(const std::vector<q::ModuleInfo> &modules, std::size_t id) {
  for (const auto &info : modules) {
    if (info.id == id)
      return &info;
  }
  return nullptr;
}

// The Flights table: Shuttle and flight (a selectable row), Launch date, Free tons, Your cargo.
void drawFlights(UiState &ui, const std::vector<q::Flight> &flights) {
  imgui::text("Flights");
  constexpr ImGuiTableFlags kFlags = ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg;
  if (!ImGui::BeginTable("##flights", 4, kFlags))
    return;
  ImGui::TableSetupColumn("Shuttle and flight");
  ImGui::TableSetupColumn("Launch date");
  ImGui::TableSetupColumn("Free tons");
  ImGui::TableSetupColumn("Your cargo");
  ImGui::TableHeadersRow();
  for (std::size_t i = 0; i < flights.size(); ++i) {
    const auto &flight = flights[i];
    ImGui::TableNextRow();
    ImGui::TableSetColumnIndex(0);
    const std::string label = flight.vehicleName + " " + std::to_string(flight.flight);
    if (imgui::selectable(label + "##flight" + std::to_string(i), ui.flight == i))
      ui.flight = i;
    ImGui::TableSetColumnIndex(1);
    ImGui::TextUnformatted(date(flight.launchDate).c_str());
    ImGui::TableSetColumnIndex(2);
    ImGui::TextUnformatted(std::to_string(flight.freeTons).c_str());
    ImGui::TableSetColumnIndex(3);
    ImGui::TextUnformatted(std::to_string(flight.ownCargo).c_str());
  }
  ImGui::EndTable();
}

// Load: a module combo of the available modules, its tons and price, and Load Module.
void drawLoad(
    const game::Game &game,
    UiState &ui,
    Intents &out,
    const std::vector<q::Flight> &flights) {
  imgui::text("Load");
  std::vector<q::ModuleInfo> available;
  for (const auto &info : q::catalogue(game, ui.player)) {
    if (info.available)
      available.push_back(info);
  }
  if (ui.loadModule && !findModule(available, *ui.loadModule))
    ui.loadModule.reset();

  const auto *selected = ui.loadModule ? findModule(available, *ui.loadModule) : nullptr;
  imgui::text("Module");
  ImGui::SameLine();
  ImGui::SetNextItemWidth(200.0f);
  const std::string caption = selected ? selected->name : std::string("None");
  if (ImGui::BeginCombo("##loadmodule", caption.c_str())) {
    for (const auto &info : available) {
      const bool chosen = ui.loadModule && *ui.loadModule == info.id;
      if (ImGui::Selectable((info.name + "##loadmodule" + std::to_string(info.id)).c_str(), chosen))
        ui.loadModule = info.id;
    }
    ImGui::EndCombo();
  }

  if (selected) {
    imgui::valueRow("Tons", std::to_string(selected->tons));
    imgui::valueRow("Price", money(selected->price));
  } else {
    imgui::text("Choose a module to load.");
  }

  // The load needs a module and a flight that has not left yet (the same test the game uses).
  const bool flightOk = ui.flight < flights.size() && flights[ui.flight].loadable;
  if (imgui::button("Load Module", selected != nullptr && flightOk)) {
    add(out, loadModule(ui.player, flights[ui.flight].index, *ui.loadModule));
  }
}

// Ready on shuttles: each module type with stock waiting for the player.
void drawReadyStock(const game::Game &game, UiState &ui) {
  imgui::text("Ready on shuttles");
  const auto modules = q::catalogue(game, ui.player);
  for (const auto &stock : q::readyStock(game, ui.player)) {
    const auto *info = findModule(modules, stock.module);
    if (info)
      imgui::valueRow(info->name, std::to_string(stock.count));
    else
      imgui::notPorted("Module " + std::to_string(stock.module));
  }
}

} // namespace

void drawShuttles(const game::Game &game, UiState &ui, Intents &out) {
  if (!shuttlesTabShown(game))
    return;
  const ImGuiIO &io = ImGui::GetIO();
  ImGui::SetNextWindowPos(ImVec2(0.0f, 84.0f));
  ImGui::SetNextWindowSize(ImVec2(io.DisplaySize.x, io.DisplaySize.y - kBarsHeight));
  ImGui::Begin("##shuttles", nullptr, kFixedWindow);
  ImGui::BeginDisabled(ui.modal != Modal::None);

  // The first look of the quarter makes flights (activities.md R7). The command is applied
  // after the frame, so this frame still shows the list without them. A tab under a modal
  // has not been looked at yet.
  if (ui.modal == Modal::None && game.isPlayerTurn(ui.player) &&
      !q::shuttlesOpened(game, ui.player))
    add(out, openShuttles(ui.player));

  const auto flights = q::flights(game, ui.player);
  if (ui.flight >= flights.size())
    ui.flight = 0;

  ImGui::BeginChild("##shuttleleft", ImVec2(io.DisplaySize.x * 0.6f - 8.0f, 0.0f));
  drawFlights(ui, flights);
  ImGui::Separator();
  drawReadyStock(game, ui);
  ImGui::EndChild();
  ImGui::SameLine();
  ImGui::BeginChild("##shuttleright", ImVec2(0.0f, 0.0f));
  drawLoad(game, ui, out, flights);
  ImGui::EndChild();

  ImGui::EndDisabled();
  ImGui::End();
}

} // namespace eos::frontend
