// Probes screen and Launch Probe modal, headless (P11 T13, 3.6 "F5 Probes"). Every number
// comes from game::queries; every change is an Intents helper.
#include "Probes.hpp"

#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "../../game/queries/Finance.hpp"
#include "../../game/queries/Probes.hpp"
#include "../Format.hpp"
#include "../Intents.hpp"
#include "../imgui/Widgets.hpp"
#include "imgui.h"

namespace eos::frontend {

namespace {

namespace q = eos::game::queries;
using eos::model::MegacreditDelta;
using eos::model::Megacredits;

constexpr float kBarsHeight = 84.0f + 28.0f; // TopBar.cpp: top bar and status line
constexpr ImGuiWindowFlags kFixedWindow = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
    ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings |
    ImGuiWindowFlags_NoBringToFrontOnFocus;

// "In orbit" for a probe that has arrived, else "n Q".
std::string etaText(std::uint8_t quarters) {
  return quarters == 0 ? std::string("In orbit") : std::to_string(quarters) + " Q";
}

// The cash left after the probe price; a negative result as a signed delta.
std::string cashAfterText(Megacredits cash, Megacredits price) {
  const auto after =
      static_cast<std::int64_t>(cash.ticks()) - static_cast<std::int64_t>(price.ticks());
  if (after < 0)
    return delta(MegacreditDelta::from_ticks(after));
  return money(Megacredits::from_ticks_unchecked(static_cast<std::uint32_t>(after)));
}

std::string directorName(const game::Game &game, std::size_t player) {
  const auto &setups = game.playerSetups();
  return player < setups.size() ? setups[player].name : std::string("--");
}

void drawProbeTable(const game::Game &game, const std::vector<q::ProbeRow> &rows) {
  constexpr ImGuiTableFlags kFlags = ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg;
  if (!ImGui::BeginTable("##probetable", 5, kFlags))
    return;
  ImGui::TableSetupColumn("Probe #");
  ImGui::TableSetupColumn("Director");
  ImGui::TableSetupColumn("Planet");
  ImGui::TableSetupColumn("Body");
  ImGui::TableSetupColumn("ETA");
  ImGui::TableHeadersRow();
  for (const auto &row : rows) {
    ImGui::TableNextRow();
    ImGui::TableSetColumnIndex(0);
    ImGui::TextUnformatted(std::to_string(row.number).c_str());
    ImGui::TableSetColumnIndex(1);
    ImGui::TextUnformatted(directorName(game, row.owner).c_str());
    ImGui::TableSetColumnIndex(2);
    ImGui::TextUnformatted(row.planetName.c_str());
    ImGui::TableSetColumnIndex(3);
    ImGui::TextUnformatted(row.bodyName.c_str());
    ImGui::TableSetColumnIndex(4);
    ImGui::TextUnformatted(etaText(row.quartersLeft).c_str());
  }
  ImGui::EndTable();
}

// Launch Probe modal: a tree of planets and their bodies on the left; Cost, ETA, Cash
// after and Launch on the right. Opened by the Launch Probe button of this screen.
void drawLaunchModal(const game::Game &game, UiState &ui, Intents &out) {
  const ImGuiIO &io = ImGui::GetIO();
  const auto targets = q::launchTargets(game, ui.player);
  const auto price = q::probePrice(game);
  const auto cash = q::bank(game, ui.player).cash;

  std::map<std::size_t, std::vector<q::LaunchTarget>> byPlanet;
  for (const auto &target : targets)
    byPlanet[target.planet].push_back(target);

  const q::LaunchTarget *chosen = nullptr;
  for (const auto &target : targets) {
    if (target.planet == ui.probePlanet && target.body == ui.probeBody)
      chosen = &target;
  }

  ImGui::SetNextWindowPos(
      ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f),
      ImGuiCond_Always,
      ImVec2(0.5f, 0.5f));
  ImGui::SetNextWindowSize(ImVec2(620.0f, 460.0f));
  ImGui::Begin(
      "Launch Probe##modal",
      nullptr,
      ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
          ImGuiWindowFlags_NoSavedSettings);

  ImGui::BeginChild("##targets", ImVec2(300.0f, -4.0f), ImGuiChildFlags_Borders);
  for (const auto &[planet, bodies] : byPlanet) {
    const std::string name = bodies.front().planetName;
    if (!ImGui::TreeNodeEx(
            (name + "###planet" + std::to_string(planet)).c_str(), ImGuiTreeNodeFlags_DefaultOpen))
      continue;
    for (const auto &body : bodies) {
      const bool selected = ui.probePlanet == body.planet && ui.probeBody == body.body;
      if (imgui::selectable(body.planetName + " / " + body.name, selected)) {
        ui.probePlanet = body.planet;
        ui.probeBody = body.body;
      }
    }
    ImGui::TreePop();
  }
  ImGui::EndChild();
  ImGui::SameLine();

  ImGui::BeginGroup();
  imgui::valueRow("Cost", money(price));
  if (chosen)
    imgui::valueRow("ETA", etaText(chosen->eta));
  else
    imgui::text("Choose a planet and a body.");
  imgui::valueRow("Cash after", cashAfterText(cash, price));
  // Launch needs a chosen body and the price in cash on hand.
  const bool canLaunch = chosen != nullptr && cash.ticks() >= price.ticks();
  if (imgui::button("Launch", canLaunch)) {
    add(out, launchProbe(ui.player, chosen->planet, chosen->body, chosen->option));
    ui.modal = Modal::None;
  }
  ImGui::EndGroup();
  ImGui::End();
}

} // namespace

void drawProbes(const game::Game &game, UiState &ui, Intents &out) {
  const ImGuiIO &io = ImGui::GetIO();
  ImGui::SetNextWindowPos(ImVec2(0.0f, 84.0f));
  ImGui::SetNextWindowSize(ImVec2(io.DisplaySize.x, io.DisplaySize.y - kBarsHeight));
  ImGui::Begin("##probes", nullptr, kFixedWindow);
  ImGui::BeginDisabled(ui.modal != Modal::None);

  const auto rows = q::probes(game);
  imgui::text("Probes (" + std::to_string(rows.size()) + ")");
  imgui::text("To launch a probe you need " + money(q::probePrice(game)) + " Cash On Hand");
  if (imgui::button("Launch Probe"))
    ui.modal = Modal::LaunchProbe;
  drawProbeTable(game, rows);

  ImGui::EndDisabled();
  ImGui::End();

  if (ui.modal == Modal::LaunchProbe)
    drawLaunchModal(game, ui, out);
}

} // namespace eos::frontend
