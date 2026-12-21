// Station information above the grid (P11 T9; T24 replaces the body).
#include "StationPanel.hpp"

#include <string>

#include "../../app/GameSession.hpp"
#include "../../game/queries/Stations.hpp"
#include "../imgui/Widgets.hpp"

namespace eos::frontend {

void drawStationPanel(const game::Game &game, UiState &ui, Intents &) {
  namespace q = eos::game::queries;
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
  imgui::valueRow("Class", info->className);
  // The station's start quarter is not in a query (no Stations field).
  imgui::notPorted("Start date");
  imgui::text(
      "Orbiting: " + (info->location.empty() ? std::string("--") : info->location) + " / " +
      info->planetName);
  imgui::valueRow("Crew", std::to_string(info->crew));
}

} // namespace eos::frontend
