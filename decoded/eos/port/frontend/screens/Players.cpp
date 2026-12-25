// Modal Players: who has ended the quarter, and what the host can do about it (P17 3.8).
#include "Players.hpp"

#include <cstddef>
#include <cstdint>
#include <string>

#include "../imgui/Layout.hpp"
#include "../imgui/Widgets.hpp"
#include "imgui.h"

namespace eos::frontend {

namespace {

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

} // namespace

void drawPlayersModal(UiState &ui) {
  if (!imgui::beginModal("Players##players", ImVec2(620.0f, 0.0f), ui.modal == Modal::Players))
    return;
  const NetView &net = ui.net;
  for (std::size_t s = 0; s < net.seats.size(); ++s) {
    const NetSeat &seat = net.seats[s];
    if (seat.kind != game::PlayerKind::kHuman)
      continue;
    const bool own = s == net.seat;
    const std::string name = seat.name.empty() ? "Slot " + std::to_string(s + 1) : seat.name;
    imgui::text(name + ": " + stateText(seat));
    if (own) {
      if ((net.ended || net.standIn) && imgui::button("Take back"))
        ui.netRequests.push_back(TakeBack{});
    } else if (net.host) {
      const auto id = static_cast<std::uint8_t>(s);
      const std::string tag = "##" + std::to_string(s + 1);
      if (imgui::button("End with moves so far" + tag, seat.progress == NetProgress::Playing))
        ui.netRequests.push_back(EndFor{id});
      ImGui::SameLine();
      if (imgui::button("Computer plays" + tag, seat.progress != NetProgress::ComputerStands))
        ui.netRequests.push_back(StandIn{id});
      ImGui::SameLine();
      if (imgui::button("Wait for them" + tag, seat.progress != NetProgress::Playing))
        ui.netRequests.push_back(WaitFor{id});
      ImGui::SameLine();
      if (imgui::button("Release seat" + tag, seat.presence != NetPresence::Open))
        ui.netRequests.push_back(Release{id});
    }
    ImGui::Spacing();
  }
  ImGui::Separator();
  if (imgui::button("Close"))
    ui.modal = Modal::None;
  imgui::endModal();
}

} // namespace eos::frontend
